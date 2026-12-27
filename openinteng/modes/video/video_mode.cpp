// video_mode.cpp: the owner's Video mode's engine (video_mode.h says what and why). Written 2026-11-22 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// ONE WORKER, ONE JOB AT A TIME. A job (a load, a read again for another fit, or a film made for Preview or Save) runs on its own thread with copies of what it needs, and
// says how far it is in an atomic; the editor's thread takes its end in VideoMode_Frame and only then touches what it made. The editor's thread never waits on a job but
// when the mode is left: a load or a preview is told to stop first (the read's progress answers false, VideoImportResult::Stopped); a SAVE is waited for whole and put
// in place (modified 2026-11-30 by Melanikus (Vasquez), the owner's Blind Melon film: the save's safeguard, video_mode.h). The encoder is called by one job at a time.
#include "video_mode.h"

#include <stdio.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <stdexcept>
#include <thread>

#include <windows.h>
#include <commdlg.h>

#include "dialogs.h"
#include "editor_shared.h"
#include "fmv_files.h"
#include "message_numbers.h"
#include "smk_encoder.h"
#include "smk_header.h"
#include "video_drop.h"
#include "video_make.h"
#include "video_words.h"   // the words a person reads: the inside label out, a refusal always says why
#ifndef _WIN32
#include "../../platform/linux/stand-ins/crash_report_linux.h"   // Linux: a worker thread gives itself an alternate stack first, so a stack overflow on it is reported (CrashReport_ThisThread)
#endif

void LogString(const std::string &logString);   // avpx logString.cpp: the editor's log

namespace
{
	enum class JobKind
	{
		Load,      // the file read, judged, its first still made, then the clip read in its first fit
		Refit,     // the held file read again in another fit
		Make,      // the clip cut, levelled and encoded: for Preview or for Save
	};

	// What a job is given and what it gives back. The editor's thread writes the inputs before the job starts and reads the outputs only once `done` is set
	struct Job
	{
		JobKind kind = JobKind::Load;
		std::atomic<int32_t> percent{ 0 };
		std::atomic<bool> stop{ false };
		std::atomic<bool> done{ false };

		// in
		std::wstring path;                        // Load
		std::shared_ptr<std::vector<uint8_t> const> bytes;   // Refit, and Load's out
		wchar_t const *contentType = nullptr;
		host::VideoImportFit fit = host::VideoImportFit::Fit;
		// Make: the held clip itself, shared and never changed (no copy of it: Vasquez's MEDIUM on b6956a3d), and the cut's frames fromFrame .. toFrame - 1
		std::shared_ptr<host::VideoImportClip const> source;
		int32_t fromFrame = 0, toFrame = 0;
		double volumeDb = 0.0;
		int32_t saveNumber = -1;                  // Make: -1 Preview, else the message number to save as
		bool stockFilm = false;                   // Make: that number is one of Rebellion's own films no level uses (its words say so)

		// out
		host::VideoImportResult result = host::VideoImportResult::BadCall;
		std::string why;
		host::VideoImportInfo info;               // Load
		host::VideoImportClip read;               // Load, Refit
		std::vector<uint8_t> still;               // Load
		uint32_t stillWidth = 0, stillHeight = 0;
		std::vector<uint8_t> smk;                 // Make

		// SAVE (video_mode.h, THE SAVE'S SAFEGUARD): where the film goes, the part written beside it, and the backup folder, set before the job starts; what the part
		// was read back to hold, set by the job; the part is put in place by the editor's thread (Finish), or taken away by the job when it ends any other way
		std::string filmName;                     // "message277.smk"
		std::wstring filmPath, partPath, backupFolder;
		model::SmkContents checked;
		// how far a save is, for the % view's words: written by the job, read by the editor's thread each frame (SaveStep, the frames and the sound read back)
		std::atomic<int32_t> step{ 0 };
		std::atomic<uint32_t> checkedFrames{ 0 }, allFrames{ 0 };
		std::atomic<uint64_t> checkedSound{ 0 }, allSound{ 0 };
	};

	// A save's steps, as its % view says them (SaveProgressWords)
	enum class SaveStep : int32_t
	{
		Encoding = 0,   // the encoder at work (it gives no count of its own: one call)
		Writing,        // the film written beside its place
		Checking,       // read back from the disk, frame by frame
		Placing,        // checked: waiting for the editor's thread to put it in place
	};

	// FOR THE UNIT TEST ONLY (VideoMode_SetSaveStepWatch): set only while no job runs, read by the job's worker
	std::function<void(const char *step)> saveStepWatch;   // const-first inside std::function: Snyk Code skips a header written east-const there (checks.yml)

	// FOR THE HARNESS ONLY (VideoMode_SetSaveHoldMs): set once at the editor's start, read by the job's worker
	std::atomic<int32_t> saveHoldMs{ 0 };

	host::VideoModeView view;
	std::string sayWords;   // the status line's words (statusWords copies them)

	// the video held: its file's bytes (kept, so another fit reads it again), its probe, and its clip in the fit now shown
	std::shared_ptr<std::vector<uint8_t> const> heldBytes;
	wchar_t const *heldType = nullptr;
	host::VideoImportInfo heldInfo;
	// THE CLIP HELD, owned by a shared pointer to a clip no one changes (a new read replaces it whole), so a Make job reads its pictures where they are, with no
	// copy: Vasquez's MEDIUM on b6956a3d, a whole copy of it (370 MB at 600 s) asked for on the editor's own thread, outside every catch, ended a 32-bit editor
	// that couldn't find the memory. Held() reads it: an empty clip when none is held
	std::shared_ptr<host::VideoImportClip const> heldClip;

	host::VideoImportClip const &Held()
	{
		static host::VideoImportClip const none;

		return heldClip ? *heldClip : none;
	}

	std::unique_ptr<Job> job;
	std::thread worker;
	host::FmvPreviewPlace previewPlace;
	bool previewStarted = false;   // the preview that is on is this mode's own (started by Preview's end; FmvPreview_On says whether it still is)
	bool previewEndSaid = false;   // the words of this preview's end were said (once), or the preview was started again: VideoMode_Frame
	std::string previewSaid;       // the status line's words as that preview's start left them ("Previewing what the game will play: ..."): VideoMode_Frame reads them

	// AT THE PROGRAM'S END a job still going is told to stop and waited for: a std::thread still running when it is destroyed ends the program (std::terminate).
	// Declared after the worker and the job, so it goes first
	struct WorkerEnd
	{
		~WorkerEnd()
		{
			if (job)
			{
				job->stop = true;
			}

			if (worker.joinable())
			{
				worker.join();
			}

			// a save that ended here was never put in place (VideoMode_Leave puts one there): its part is taken away, so no half of a film is left beside it
			if (job && !job->partPath.empty())
			{
				DeleteFileW(job->partPath.c_str());
			}
		}
	} workerEnd;

	void Say(std::string const &words)
	{
		sayWords = host::VideoWords_ForThePerson(words);   // (Import video's inside label is taken out here, the one place every status word of this mode goes through)
		statusWords = sayWords.c_str();
	}

	// a length as the film's own words say one ("6 s", "3.5 s"), so the clip and the film made from it say it the same way
	std::string Seconds(double seconds)
	{
		return model::SmkHeader_SecondsWords(seconds);
	}

	double LengthSeconds()
	{
		return (double)Held().frameCount / host::kVideoImportFramesPerSecond;
	}

	// The view's words from what is held: the rectangle, the cut, the volume
	void Describe()
	{
		view.fitWords = host::VideoImport_FitWords(heldInfo.width, heldInfo.height, heldInfo.parWidth, heldInfo.parHeight, view.fit);

		if (!host::VideoImport_SourceRect(heldInfo.width, heldInfo.height, heldInfo.parWidth, heldInfo.parHeight, view.fit, view.sourceRect))
		{
			view.sourceRect[0] = view.sourceRect[1] = view.sourceRect[2] = view.sourceRect[3] = 0.0;
		}

		int32_t const from = host::VideoMake_FrameAt(view.fromSeconds, Held().frameCount);
		int32_t const to = host::VideoMake_FrameAt(view.toSeconds, Held().frameCount);

		view.cutWords = "from " + Seconds(view.fromSeconds) + " to " + Seconds(view.toSeconds) + ": " + Seconds((double)(to - from) / host::kVideoImportFramesPerSecond) + ", " +
			std::to_string((long long)(to - from)) + " frames";
		view.volumeWords = host::VideoMake_VolumeWords(false, view.volumeDb);
	}

	// A file's bytes, read whole (a film the job wrote, read back); false with words
	bool ReadBack(std::wstring const &path, std::vector<uint8_t> *bytes, std::string *why)
	{
		HANDLE const file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		LARGE_INTEGER size = {};

		if (file == INVALID_HANDLE_VALUE)
		{
			*why = "Windows won't open it (error " + std::to_string((unsigned long)GetLastError()) + ")";
			return false;
		}

		// a film this editor made is at most what its encoder can write in memory: far under 2 GB in a 32-bit editor, so the size fits a size_t
		bool good = GetFileSizeEx(file, &size) && size.QuadPart >= 0 && (unsigned long long)size.QuadPart <= (unsigned long long)INT32_MAX;

		if (good)
		{
			bytes->assign((size_t)size.QuadPart, 0);
		}

		size_t done = 0;

		while (good && done < bytes->size())
		{
			DWORD const ask = (DWORD)(bytes->size() - done > (1u << 24) ? (1u << 24) : bytes->size() - done);
			DWORD got = 0;

			good = ReadFile(file, bytes->data() + done, ask, &got, nullptr) && got == ask;
			done += got;
		}

		CloseHandle(file);

		if (!good)
		{
			*why = "Windows didn't read it whole";
		}

		return good;
	}

	// The save's % view, in words (VideoModeView::progressWords)
	std::string SaveProgressWords(Job const &j)
	{
		switch ((SaveStep)j.step.load())
		{
			case SaveStep::Encoding:
				return "encoding the film (the encoder gives no count of its own)";
			case SaveStep::Writing:
				return "writing it beside FMVs\\" + j.filmName;
			case SaveStep::Checking:
				return "checking it: frame " + std::to_string((unsigned long long)j.checkedFrames.load()) + " of " + std::to_string((unsigned long long)j.allFrames.load()) +
					", sound " + model::SmkHeader_SecondsWords((double)j.checkedSound.load() / host::kVideoImportSoundRate) + " of " +
					model::SmkHeader_SecondsWords((double)j.allSound.load() / host::kVideoImportSoundRate);
			case SaveStep::Placing:
				return "checked: putting it in place";
		}

		return std::string();
	}

	// THE SAVE'S SAFEGUARD, on the worker (video_mode.h): the film made, written beside its place, read back and checked against what was made: `frames` frames, and
	// exactly the sound the encoder keeps of `pcmBytes`. Done leaves the checked part for the editor's thread to put in place (Finish); any other end takes the part
	// away, so the film there stays as it was. The step watch (the unit test's) is told each step
	void SaveBeside(Job *j, uint32_t frames, uint64_t pcmBytes)
	{
		auto const step = [j](SaveStep now, char const *name) {
			j->step = (int32_t)now;

			if (saveStepWatch)
			{
				saveStepWatch(name);
			}
		};
		auto const refused = [j](host::VideoImportResult result, std::string const &words) {
			DeleteFileW(j->partPath.c_str());
			j->result = result;
			j->why = words;
		};

		j->allFrames = frames;
		j->allSound = host::VideoMake_FilmSoundBytes(frames, pcmBytes);
		j->percent = 55;
		step(SaveStep::Writing, "encoded");

		if (j->stop)
		{
			j->result = host::VideoImportResult::Stopped;
			return;
		}

		// a part of this editor's own left by a crash is taken away first (its name holds this editor's process id: never another editor's)
		std::string why;

		DeleteFileW(j->partPath.c_str());

		if (!host::Smk_WriteNew(j->partPath, j->smk, &why))
		{
			refused(host::VideoImportResult::BadCall, "Not saved: the film couldn't be written beside FMVs\\" + j->filmName + ": " + why);
			return;
		}

		j->percent = 60;
		step(SaveStep::Checking, "written");

		// the harness's hold (VideoMode_SetSaveHoldMs: 0 for the editor's own), ended at once by a stop
		for (int32_t waited = 0; waited < saveHoldMs.load() && !j->stop.load(); waited += 10)
		{
			Sleep(10);
		}

		// read back as the game will find it: every frame, then exactly the frames and the sound that were made
		std::vector<uint8_t> back;
		model::SmkContents got;

		if (!ReadBack(j->partPath, &back, &why))
		{
			refused(host::VideoImportResult::BadCall, "Not saved: the film written beside FMVs\\" + j->filmName + " can't be read back: " + why);
			return;
		}

		bool const whole = model::SmkFile_Check(back.data(), back.size(), &got, &why, [j](uint32_t done, uint32_t all, uint64_t sound) {
			j->checkedFrames = done;
			j->checkedSound = sound;
			j->percent = 60 + (int32_t)(39ull * done / (all ? all : 1u));
			return !j->stop.load();
		});

		if (!whole)
		{
			refused(j->stop ? host::VideoImportResult::Stopped : host::VideoImportResult::BadCall, "Not saved: the film written beside FMVs\\" + j->filmName +
				" was refused on reading it back: " + why);
			return;
		}

		if (got.frames != frames || got.soundBytes != j->allSound.load())
		{
			refused(host::VideoImportResult::BadCall, "Not saved: the film read back holds " + std::to_string((unsigned long long)got.frames) + " frames and " +
				std::to_string((unsigned long long)got.soundBytes) + " bytes of sound, where " + std::to_string((unsigned long long)frames) + " frames and " +
				std::to_string((unsigned long long)j->allSound.load()) + " were made");
			return;
		}

		// and byte for byte the film that was made (Drake's question on 912294c2: the walk and the counts alone don't prove every byte)
		if (back.size() != j->smk.size() || !std::equal(back.begin(), back.end(), j->smk.begin()))
		{
			size_t at = 0;

			while (at < back.size() && at < j->smk.size() && back[at] == j->smk[at])
			{
				at++;
			}

			refused(host::VideoImportResult::BadCall, "Not saved: the film read back differs from the one made from byte " + std::to_string((unsigned long long)at) + " (" +
				std::to_string((unsigned long long)back.size()) + " bytes read, " + std::to_string((unsigned long long)j->smk.size()) + " made)");
			return;
		}

		j->checked = got;
		j->percent = 99;
		step(SaveStep::Placing, "checked");

		if (j->stop)
		{
			refused(host::VideoImportResult::Stopped, std::string());
			return;
		}

		j->result = host::VideoImportResult::Done;
	}

	// THE JOB'S WORK, on the worker (WorkSafely below runs it)
	void WorkOn(Job *j)
	{
		auto const progress = [j](int32_t percent) { j->percent = percent; return !j->stop.load(); };

		if (j->kind == JobKind::Load)
		{
			std::vector<uint8_t> bytes;

			j->result = host::VideoImport_ReadFile(j->path, &bytes, &j->why);

			if (j->result == host::VideoImportResult::Done)
			{
				j->contentType = host::VideoImport_ContentType(j->path);
				j->result = host::VideoImport_Probe(bytes, j->contentType, &j->info, &j->why);
			}

			if (j->result == host::VideoImportResult::Done)
			{
				// a picture not of 128 : 96's shape starts on Fit (the whole picture, black bars), the owner's first answer
				j->fit = host::VideoImportFit::Fit;
				j->result = host::VideoImport_Still(bytes, j->contentType, 0, (uint32_t)host::kVideoModeMostStillSide, &j->still, &j->stillWidth, &j->stillHeight, &j->why);
			}

			if (j->result == host::VideoImportResult::Done)
			{
				j->result = host::VideoImport_ReadBytes(bytes, j->contentType, j->fit, &j->read, &j->why, host::kVideoImportMostSeconds, progress);
			}

			j->bytes = std::make_shared<std::vector<uint8_t> const>(std::move(bytes));
		}
		else if (j->kind == JobKind::Refit)
		{
			j->result = host::VideoImport_ReadBytes(*j->bytes, j->contentType, j->fit, &j->read, &j->why, host::kVideoImportMostSeconds, progress);
		}
		else
		{
			// the film: the cut's sound (copied here, inside Work's catch) brought to the level and volume, then the encoder linked in, given the cut's pictures where
			// the held clip has them (one call: half way when it starts, all when it ends)
			std::string levelWords;
			host::SmkEncoder encoder;
			uint8_t const *firstFrame = nullptr;
			host::VideoImportClip sound;

			if (!j->source || !host::VideoMake_Cut(*j->source, j->fromFrame, j->toFrame, &firstFrame, &sound))
			{
				j->result = host::VideoImportResult::BadCall;
				j->why = "Not made: the cut holds no frame";
				return;
			}

			host::VideoMake_Level(&sound, host::kVideoMakeStockLevel, j->volumeDb, &levelWords);
			j->percent = 50;

			// the bytes the held clip has from the cut's first picture to its end, so the encoder holds the cut to them itself
			std::vector<uint8_t> const &pictures = j->source->frames;
			size_t const held = pictures.size() - (size_t)(firstFrame - pictures.data());

			if (j->stop)
			{
				j->result = host::VideoImportResult::Stopped;
			}
			else if (!host::SmkEncoder_BuiltIn(&encoder) || !host::SmkEncoder_EncodeFrames(encoder, firstFrame, held, sound.frameCount, sound.sound.empty() ? nullptr :
				sound.sound.data(), sound.sound.size(), &j->smk, &j->why))
			{
				j->result = host::VideoImportResult::BadCall;
				j->why = "Not made: the encoder refused it" + (j->why.empty() ? std::string() : ": " + j->why);
			}
			else if (j->saveNumber >= 0)
			{
				SaveBeside(j, (uint32_t)sound.frameCount, sound.sound.size());
			}
			else
			{
				j->result = host::VideoImportResult::Done;
				j->percent = 100;
			}
		}

	}

	// A job's work, with nothing it throws let out of its thread: a video too big for this 32-bit program's memory (std::bad_alloc, the one thing the read and
	// the encoder throw) would otherwise end the editor (an exception leaving a thread is std::terminate). It ends as a refusal in words instead
	void Work(Job *j)
	{
		#ifndef _WIN32
		host::CrashReport_ThisThread();   // first thing on this thread: its own alternate stack for the crash record
		#endif

		try
		{
			WorkOn(j);
		}
		catch (std::exception const &)
		{
			// a save's part, if it was written, never outlives a job that ended this way (the film there stays as it was)
			if (!j->partPath.empty())
			{
				DeleteFileW(j->partPath.c_str());
			}

			j->read = host::VideoImportClip();
			j->source.reset();
			j->smk.clear();
			j->still.clear();
			j->result = host::VideoImportResult::CantRead;
			j->why = "there is not the memory for this video in the editor (a shorter video may fit)";
		}

		j->done = true;
	}

	bool Busy()
	{
		return job != nullptr;
	}

	// A job started on its worker; false (said) when Windows gives no thread for it (std::thread throws then: caught here, so it never leaves the window's own handler)
	bool Start(std::unique_ptr<Job> next)
	{
		host::VideoModePhase const before = view.phase;

		job = std::move(next);
		view.percent = 0;
		view.phase = job->kind == JobKind::Make ? host::VideoModePhase::Making : host::VideoModePhase::Loading;

		try
		{
			worker = std::thread(Work, job.get());
		}
		catch (std::exception const &)
		{
			job.reset();
			view.phase = before;
			Say("Not started: Windows gave the editor no thread for it");
			return false;
		}

		return true;
	}

	// The game folder's FMVs folder, and a film's name there as the status line writes it
	std::string FmvsFolder()
	{
		return host::FmvFiles_Folder(theGameFolder);
	}

	std::wstring Wide(std::string const &narrow)
	{
		int const letters = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), nullptr, 0);
		std::wstring wide(letters > 0 ? (size_t)letters : 0, L'\0');

		if (letters > 0)
		{
			MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), &wide[0], letters);
		}

		return wide;
	}

	// The time now, for a backup's name: "20261122-131500"
	std::wstring Stamp()
	{
		SYSTEMTIME now;
		wchar_t text[32];

		GetLocalTime(&now);
		swprintf(text, sizeof(text) / sizeof(text[0]), L"%04u%02u%02u-%02u%02u%02u", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
		return text;
	}

	// The made film's own line ("SMK2 128 x 96, 45 frames at 15 fps (3 s), 22050 Hz 8-bit mono"), from its header
	std::string FilmWords(std::vector<uint8_t> const &smk)
	{
		model::SmkHeader header;

		return model::SmkHeader_Read(smk.data(), smk.size(), &header) == model::SmkRead::Read ? model::SmkHeader_Words(header) : std::string("a film the editor can't read back");
	}

	// THE JOB'S END, on the editor's thread
	void Finish()
	{
		worker.join();

		std::unique_ptr<Job> const ended = std::move(job);

		if (ended->kind == JobKind::Load)
		{
			if (ended->result != host::VideoImportResult::Done)
			{
				view.phase = Held().frameCount > 0 ? host::VideoModePhase::Loaded : host::VideoModePhase::Empty;
				Say(ended->result == host::VideoImportResult::Stopped ? "Not loaded: stopped" :
					"Not loaded: " + (ended->why.empty() ? std::string(host::VideoImport_Words(ended->result)) : ended->why));
				return;
			}

			size_t const slash = ended->path.find_last_of(L"\\/");

			heldBytes = ended->bytes;
			heldType = ended->contentType;
			heldInfo = ended->info;
			heldClip = std::make_shared<host::VideoImportClip>(std::move(ended->read));   // (made as a plain clip, held as a const one: Snyk Code can't parse make_shared of a const type)
			view.name = host::VideoDrop_Words(slash == std::wstring::npos ? ended->path : ended->path.substr(slash + 1));
			view.sourceWidth = heldInfo.width;
			view.sourceHeight = heldInfo.height;
			// (a sound there but not taken, media_parsers.h: the video comes in silent, and the status line says why. "with sound" only when the clip holds one: a look at the file can find a
			// sound that the read then could not read. A cut or damaged file: what could not be read is said after, 2026-12-21)
			view.sourceWords = view.name + ": " + std::to_string(heldInfo.width) + " x " + std::to_string(heldInfo.height) + ", " + Seconds(LengthSeconds()) + ", " +
				(heldInfo.hasSound && !heldClip->sound.empty() ? "with sound" : heldInfo.soundLeftOut.empty() ? "no sound" : "silent: " + heldInfo.soundLeftOut) +
				(heldClip->lostWords.empty() ? "" : ". " + heldClip->lostWords);
			if (!heldInfo.hasSound && !heldInfo.soundLeftOut.empty())
			{
				LogString("Video mode: " + view.name + " comes in silent: " + heldInfo.soundLeftOut);   // the status line says it too (above); the log keeps it
			}

			view.still = std::move(ended->still);
			view.stillWidth = ended->stillWidth;
			view.stillHeight = ended->stillHeight;
			view.fit = ended->fit;
			view.fromSeconds = 0.0;
			view.toSeconds = LengthSeconds();
			view.volumeDb = 0.0;
			view.loadedClips++;
			view.phase = host::VideoModePhase::Loaded;
			Describe();
			Say(view.sourceWords);
			return;
		}

		if (ended->kind == JobKind::Refit)
		{
			view.phase = host::VideoModePhase::Loaded;

			if (ended->result != host::VideoImportResult::Done)
			{
				Say("Not changed: " + (ended->why.empty() ? std::string(host::VideoImport_Words(ended->result)) : ended->why));
				return;
			}

			heldClip = std::make_shared<host::VideoImportClip>(std::move(ended->read));   // (made as a plain clip, held as a const one: Snyk Code can't parse make_shared of a const type)
			view.fit = ended->fit;
			Describe();
			Say(view.fitWords);
			return;
		}

		view.phase = host::VideoModePhase::Loaded;
		view.saving = false;
		view.progressWords.clear();

		// A SAVE STOPPED AFTER ITS LAST STOP CHECK (Stop the save, or Cancel, pressed once it was checked): taken away here, so "the film there stays as it was" always
		// holds (Drake's NIT 1 on 912294c2: it was put in place, saying Saved). The stop is set on this thread only, so this reads it as it stands
		if (ended->saveNumber >= 0 && ended->result == host::VideoImportResult::Done && ended->stop.load())
		{
			DeleteFileW(ended->partPath.c_str());
			ended->result = host::VideoImportResult::Stopped;
		}

		// A SAVE that ended any other way than checked: its part is taken away (by the job, or just above), so the film there is as it was, and said so
		if (ended->saveNumber >= 0 && ended->result != host::VideoImportResult::Done)
		{
			bool const there = GetFileAttributesW(ended->filmPath.c_str()) != INVALID_FILE_ATTRIBUTES;
			std::string const kept = there ? "FMVs\\" + ended->filmName + " kept as it was" : "no FMVs\\" + ended->filmName + " made";

			Say(ended->result == host::VideoImportResult::Stopped ? "Not saved: stopped; " + kept : (ended->why.empty() ? "Not saved" : ended->why) + "; " + kept);
			return;
		}

		if (ended->result != host::VideoImportResult::Done)
		{
			Say(ended->result == host::VideoImportResult::Stopped ? "Not made: stopped" : ended->why);
			return;
		}

		std::string const folder = FmvsFolder();

		if (ended->saveNumber < 0)
		{
			// PREVIEW: the film in a scratch place of the editor's own (VideoMode_PutPreview), played by Barry's decoder where the screen says
			std::string why;

			if (!host::VideoMode_PutPreview(ended->smk, &why))
			{
				Say("Not previewed: the film couldn't be put in its scratch place" + (why.empty() ? std::string() : ": " + why));
				return;
			}

			std::string playWords, folderForPlayer, nameForPlayer, pathWhy;

			// the place as Barry's decoder opens it, in the system's own letters, whole (VideoMode_PreviewPlayerPath), or no preview, in words
			if (!host::VideoMode_PreviewPlayerPath(&folderForPlayer, &nameForPlayer, &pathWhy))
			{
				Say("Not previewed: " + pathWhy);
				return;
			}

			// drawn ON THE SCREEN, under every panel, the bar and every dialog (the owner 11-22: Save pressed during a preview opened its form under the film)
			bool const hadAPlace = (bool)previewPlace;
			bool const playing = previewPlace && host::FmvPreview_Start(folderForPlayer, nameForPlayer, host::VideoFilmFrom::PreviewTemp, layoutSettingsFile, previewPlace, &playWords,
				host::FmvPreviewLayer::UnderThePanels);

			previewStarted = playing;
			previewEndSaid = false;
			Say(playing ? "Previewing what the game will play: " + FilmWords(ended->smk) : host::VideoWords_NotPreviewed(playWords, hadAPlace));

			char const *const said = statusWords;   // as the status line holds them (its copy: a full path cut to its name)

			previewSaid = playing && said ? said : "";
			return;
		}

		// SAVE: the film the job wrote beside FMVs\message<n>.smk and checked, put in place now (VideoMake_PutInPlace: a film there kept in FMVs\backup\ first; the user
		// said Yes before this job started), and only then the % at 100
		std::string const &name = ended->filmName;
		std::wstring kept;
		std::string why;

		if (!host::VideoMake_PutInPlace(ended->partPath, ended->filmPath, ended->backupFolder, Stamp(), &kept, &why))
		{
			Say("Not saved: FMVs\\" + name + (why.empty() ? std::string() : ": " + why));
			return;
		}

		view.percent = 100;
		Say("Saved FMVs\\" + name + ", checked: " + std::to_string((unsigned long long)ended->checked.frames) + " frames and " +
			(ended->checked.soundBytes > 0 ? Seconds((double)ended->checked.soundBytes / host::kVideoImportSoundRate) + " of sound" : std::string("no sound")) +
			" read back whole: " + FilmWords(ended->smk) +
			(kept.empty() ? std::string() : "; the film it replaced is kept in FMVs\\backup") +
			(ended->stockFilm ? "; it took the place of Rebellion's own film, which Steam's \"Verify integrity of game files\" puts back over it" : std::string()));
	}

	// A film made from the held clip as the cut says. NOTHING OF THE CLIP IS COPIED HERE, on the editor's own thread (Vasquez's MEDIUM on b6956a3d): the job shares
	// the held clip and is told the cut's frames; the cut's sound is copied in the job, inside its catch, and its pictures are read where they are held
	void MakeFilm(int32_t saveNumber, bool stockFilm = false)
	{
		int32_t const from = host::VideoMake_FrameAt(view.fromSeconds, Held().frameCount);
		int32_t const to = host::VideoMake_FrameAt(view.toSeconds, Held().frameCount);

		if (!heldClip || from < 0 || to <= from || to > Held().frameCount)
		{
			Say("Not made: the cut holds no frame");
			return;
		}

		std::unique_ptr<Job> next(new Job);

		next->kind = JobKind::Make;
		next->volumeDb = view.volumeDb;
		next->saveNumber = saveNumber;
		next->stockFilm = stockFilm;
		next->source = heldClip;
		next->fromFrame = from;
		next->toFrame = to;

		// a save's places, fixed before it starts: the film, the part beside it (this editor's own, by its process id) and the backup folder
		if (saveNumber >= 0)
		{
			std::string const folder = FmvsFolder();

			next->filmName = model::MessageFmvName(saveNumber);

			if (folder.empty())
			{
				Say("Not saved: FMVs\\" + next->filmName + ": the editor knows no game folder to save it in");
				return;
			}

			next->filmPath = Wide(folder + next->filmName);
			next->partPath = next->filmPath + L".part-" + std::to_wstring((unsigned long long)GetCurrentProcessId());
			next->backupFolder = Wide(folder + "backup");
		}

		host::FmvPreview_Stop();
		Start(std::move(next));
	}

	uint32_t saveForm = 0;   // the Save form's number while it is up or waits its turn (dialogs.h); 0: none (VideoMode_SaveForm)

	// SAVE: the number from the free list (model::MessageNumbers_FreeList's rows), then the film; a film there is replaced only after a Yes
	void AskTheNumber()
	{
		host::DialogFormSpec spec;
		host::DialogWidget words, box, ok, cancel;
		std::vector<model::MessageNumberInfo> const free = model::MessageNumbers_FreeList();

		spec.title = "Save video";
		// AS WIDE AS ITS WORDS (the owner, 11-22: "Menus are drawing on top of each other"): in inteng's own letters the label is 405 pixels wide, so a window 360
		// wide had it run 58 pixels past its right edge (the state line's dialogpast; acceptance-video-save-dialog-look). 440 holds it with room on both sides;
		// the buttons keep their 20 pixels from the right edge. AND OK AND CANCEL ARE NEVER COVERED: as inteng's own Message form (strategy_screen.cpp: its buttons under
		// the list's reach), they sit below where the open list ends (the box's foot at 54, then 12 rows of 18: 270), so the list opens over the window's empty part only
		spec.width = 440;
		spec.height = 314;
		words.type = host::DialogWidgetType::Label;
		words.text = "Message number (its film is FMVs\\message<number>.smk):";
		words.box = { 12, 14, 416, 16 };
		box.type = host::DialogWidgetType::Combo;
		box.editable = true;
		box.box = { 12, 36, 330, 18 };   // one row tall: a combo's height is its row's, and each row of its open list is as tall (dialog_box.cpp)
		box.listRows = 12;

		for (model::MessageNumberInfo const &one : free)
		{
			box.items.push_back(one.words);
		}

		box.selected = box.items.empty() ? -1 : 0;
		box.text = box.items.empty() ? std::string() : box.items[0];
		ok.type = host::DialogWidgetType::Button;
		ok.text = "Ok";
		ok.box = { 240, 282, 80, 18 };
		ok.answer = host::kDialogOk;
		cancel = ok;
		cancel.text = "Cancel";
		cancel.box = { 340, 282, 80, 18 };
		cancel.answer = host::kDialogEscape;
		spec.widgets = { words, box, ok, cancel };

		saveForm = host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			saveForm = 0;   // answered: the form is gone

			if (answer != host::kDialogOk || widgets.size() < 2)
			{
				Say("Not saved");
				return;
			}

			// the number is the row's (or the typed words') first digits
			std::string const typed = widgets[1].selected >= 0 && (size_t)widgets[1].selected < widgets[1].items.size() ? widgets[1].items[(size_t)widgets[1].selected] : widgets[1].text;
			char *end = nullptr;
			long const number = strtol(typed.c_str(), &end, 10);
			model::MessageNumberInfo const info = model::MessageNumbers_Info(end && end != typed.c_str() && number >= -1000000 && number <= 1000000 ? (int32_t)number : -1);

			if (info.kind == model::MessageNumberKind::Refused)
			{
				Say("Not saved: " + info.words);
				return;
			}

			std::string const name = model::MessageFmvName(info.number);
			std::string const folder = FmvsFolder();

			if (!folder.empty() && GetFileAttributesW(Wide(folder + name).c_str()) != INVALID_FILE_ATTRIBUTES)
			{
				int32_t const n = info.number;
				bool const stock = info.kind == model::MessageNumberKind::StockFilm;

				// what the number is, said in the question itself before the Yes (Vasquez's review, 11-22): one of Rebellion's own films no level uses (both facts), a
				// number a stock level plays (that level would play the new film: 103 is stock Derelict's briefing), or a film there and nothing more known
				std::string question = "FMVs\\" + name + " is there already: replace it with this video?";

				if (stock)
				{
					question = "FMVs\\" + name + " is Rebellion's own film (no stock level plays it): replace it with this video? Steam's \"Verify integrity of game files\" will " +
						"later put Rebellion's back over yours";
				}
				else if (info.kind == model::MessageNumberKind::UsedByStock)
				{
					// naming the level (alpha.6): which stock level files play it, from message_numbers_table.cpp
					question = "FMVs\\" + name + " is there already, and a stock level plays it (" + model::MessageNumbers_StockLevels(n) +
						"): replace it with this video? That level would then play yours";
				}

				host::Dialogs_Confirm(question, [n, name, stock](bool yes)
				{
					if (!yes)
					{
						Say("Not saved: FMVs\\" + name + " kept as it was");
						return;
					}

					MakeFilm(n, stock);
				});
				return;
			}

			// A NUMBER A STOCK LEVEL PLAYS, WITH NO FILM THERE YET: asked once first, naming the level (alpha.5's known issue, "a typed stock number with no
			// film saves silently", fixed for alpha.6: it was said, then saved). A mapper may mean it, the owner's ruling: replacing stock is modding;
			// so Yes saves, as before
			if (info.kind == model::MessageNumberKind::UsedByStock)
			{
				int32_t const n = info.number;

				host::Dialogs_Confirm("FMVs\\" + name + ": a stock level plays number " + std::to_string(n) + " (" + model::MessageNumbers_StockLevels(n) +
					"), so it would play this video: save it as " + name + "?", [n, name](bool yes)
				{
					if (!yes)
					{
						Say("Not saved: FMVs\\" + name + " not made");
						return;
					}

					MakeFilm(n, false);
				});
				return;
			}

			MakeFilm(info.number, info.kind == model::MessageNumberKind::StockFilm);
		});
	}
}

uint32_t host::VideoMode_SaveForm()
{
	return saveForm;
}

host::VideoModeView const &host::VideoMode_View()
{
	return view;
}

void host::VideoMode_Frame()
{
	if (job)
	{
		view.percent = job->percent.load();
		view.saving = job->kind == JobKind::Make && job->saveNumber >= 0;
		view.progressWords = view.saving ? SaveProgressWords(*job) : std::string();

		if (job->done)
		{
			Finish();
		}
	}

	// A PREVIEW STOPPED FROM OUTSIDE THIS MODE (Drake's NIT on fb9dd458, Bishop's order 2026-12-01). Something else can stop the preview: the level opened again or
	// the view reloaded (editor_main.cpp LetGoOfTheLevelsSounds stops it before the sound system ends), or the preview losing its place (fmv_preview.cpp). Its
	// button already read Preview again (VideoMode_Previewing), but the status line still said "Previewing what the game will play: ..." with nothing playing; a
	// reopen only adds its level memory after those words. So the first frame that finds this mode's preview no longer on says "Preview stopped", the words Stop
	// says, in the place of the preview's own words, and keeps whatever was said after them (the open's "; Level memory: ..."). If the line says something else
	// by then, someone spoke since, and it is left as it is. A preview that reaches its own end is still on (FmvPreview_Ended), so this doesn't touch it (the block below does)
	if (previewStarted && !FmvPreview_On())
	{
		previewStarted = false;

		char const *const now = statusWords;
		std::string const words = now ? now : "";

		if (!previewSaid.empty() && words.compare(0, previewSaid.size(), previewSaid) == 0)
		{
			Say("Preview stopped" + words.substr(previewSaid.size()));
		}

		previewSaid.clear();
	}

	// A PREVIEW THAT REACHES ITS OWN END (2026-12-21): the film has played to its last picture, which is held on the screen (the preview is still on, FmvPreview_Ended), and the button
	// reads Preview again, but the status line said "Previewing what the game will play: ..." for as long as nobody spoke. The first frame that finds it ended says "Preview ended" in the place of
	// those words, once, as "Preview stopped" does for a stop, and keeps whatever was said after them; if the line says something else by then, someone spoke since, and it is left as it is
	if (previewStarted && !previewEndSaid && FmvPreview_On() && FmvPreview_Ended())
	{
		previewEndSaid = true;

		char const *const now = statusWords;
		std::string const words = now ? now : "";

		if (!previewSaid.empty() && words.compare(0, previewSaid.size(), previewSaid) == 0)
		{
			Say("Preview ended" + words.substr(previewSaid.size()));
		}
	}
}

void host::VideoMode_LoadingDrawn()
{
	view.loadingFrames++;
}

bool host::VideoMode_Dropped(std::vector<std::wstring> const &paths, size_t listed)
{
	std::wstring path;
	std::string why;

	if (!VideoDrop_Check(paths, listed, &path, &why))
	{
		Say(why);
		return false;
	}

	if (Busy())
	{
		Say("Not taken: the video before it is still being read or made");
		return false;
	}

	std::unique_ptr<Job> next(new Job);

	next->kind = JobKind::Load;
	next->path = path;
	FmvPreview_Stop();

	if (!Start(std::move(next)))
	{
		return false;
	}

	Say("Loading " + VideoDrop_Words(path));
	return true;
}

void host::VideoMode_Browse(void *owner)
{
	// the filter: the one list of endings (video_import.h), as "*.mp4;*.m4v;..."
	std::wstring patterns;

	for (char const *c = VideoImport_EndingsWords(); *c; c++)
	{
		patterns += *c == '.' ? std::wstring(L"*.") : (*c == ',' ? std::wstring(L";") : (*c == ' ' ? std::wstring() : std::wstring(1, (wchar_t)*c)));
	}

	std::wstring filter = L"Videos (" + patterns + L")";

	filter.push_back(L'\0');
	filter += patterns;
	filter.push_back(L'\0');
	filter.push_back(L'\0');

	wchar_t picked[32768] = {};
	OPENFILENAMEW open = {};

	open.lStructSize = sizeof(open);
	open.hwndOwner = (HWND)owner;
	open.lpstrFilter = filter.c_str();
	open.lpstrFile = picked;
	open.nMaxFile = (DWORD)(sizeof(picked) / sizeof(picked[0]));
	open.lpstrTitle = L"Load a video";
	// OFN_NODEREFERENCELINKS (Vasquez's review, the nit): a shortcut picked comes back as itself, never as its target, so the dialog never checks a target on another
	// computer, and the drop's check below refuses the .lnk as no video
	open.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT | OFN_NONETWORKBUTTON | OFN_HIDEREADONLY | OFN_EXPLORER | OFN_NODEREFERENCELINKS;

	if (!GetOpenFileNameW(&open))
	{
		Say("Load: nothing picked");
		return;
	}

	// the picked file is hostile all the same (a name can be typed in that box): the drop's own check
	VideoMode_Dropped({ std::wstring(picked) }, 1);
}

bool host::VideoMode_Press(char const *control)
{
	std::string const name = control ? control : "";

	// CANCEL: the job told to stop (a read stops at its next picture; a film being encoded at its end); its end is taken in VideoMode_Frame as any other
	if (name == "Cancel")
	{
		if (!Busy())
		{
			Say("Nothing is being read or made");
			return false;
		}

		job->stop = true;
		Say("Stopping");
		return true;
	}

	if (Busy())
	{
		Say("Wait: the video is still being " + std::string(job->kind == JobKind::Make ? "made" : "read"));
		return false;
	}

	if (Held().frameCount <= 0)
	{
		Say("Drop a video first (or use Load -> Browse)");   // the empty screen's own words for the menu (kVideoModeEmptyWords, the owner's "Load -> Browse")
		return false;
	}

	// STOP: the preview playing stopped at once (its button reads Stop while it plays: the owner 11-22, "preview stop/start"); the picture under it shows again
	if (name == "Stop")
	{
		if (!VideoMode_Previewing())
		{
			Say("Nothing is being previewed");
			return false;
		}

		FmvPreview_Stop();
		previewStarted = false;
		Say("Preview stopped");
		return true;
	}

	double const step = kVideoModeCutStepSeconds;
	double const tick = 1.0 / kVideoImportFramesPerSecond;
	double const length = LengthSeconds();

	if (name == "Fit" || name == "Crop" || name == "Expand")
	{
		VideoImportFit const fit = name == "Fit" ? VideoImportFit::Fit : (name == "Crop" ? VideoImportFit::Crop : VideoImportFit::Expand);

		if (fit == view.fit)
		{
			Say(view.fitWords);
			return true;
		}

		std::unique_ptr<Job> next(new Job);

		next->kind = JobKind::Refit;
		next->bytes = heldBytes;
		next->contentType = heldType;
		next->fit = fit;
		FmvPreview_Stop();

		VideoImportFit const before = view.fit;

		view.fit = fit;
		Describe();   // the rectangle moves at once; the frames follow the read

		if (!Start(std::move(next)))
		{
			view.fit = before;
			Describe();
			return false;
		}

		return true;
	}

	if (name == "Start-" || name == "Start+")
	{
		double const want = view.fromSeconds + (name == "Start+" ? step : -step);

		view.fromSeconds = want < 0.0 ? 0.0 : (want > view.toSeconds - tick ? view.toSeconds - tick : want);
	}
	else if (name == "End-" || name == "End+")
	{
		double const want = view.toSeconds + (name == "End+" ? step : -step);

		view.toSeconds = want > length ? length : (want < view.fromSeconds + tick ? view.fromSeconds + tick : want);
	}
	else if (name == "Volume-" || name == "Volume+")
	{
		double const want = view.volumeDb + (name == "Volume+" ? kVideoMakeVolumeStepDb : -kVideoMakeVolumeStepDb);

		view.volumeDb = want > kVideoMakeMostVolumeDb ? kVideoMakeMostVolumeDb : (want < -kVideoMakeMostVolumeDb ? -kVideoMakeMostVolumeDb : want);
	}
	else if (name == "Preview")
	{
		MakeFilm(-1);
		Say("Making the preview");
		return true;
	}
	else if (name == "Save")
	{
		AskTheNumber();
		return true;
	}
	else
	{
		Say("Video: no control named " + name);
		return false;
	}

	Describe();
	Say(name.compare(0, 6, "Volume") == 0 ? "Volume: " + view.volumeWords : "Cut: " + view.cutWords);
	return true;
}

bool host::VideoMode_Previewing()
{
	return previewStarted && FmvPreview_On() && !FmvPreview_Ended();
}

void host::VideoMode_SetPreviewPlace(FmvPreviewPlace const &place)
{
	previewPlace = place;
}

std::wstring host::VideoMode_PreviewFolder()
{
	wchar_t temp[MAX_PATH + 1] = {};
	DWORD const length = GetTempPathW(MAX_PATH, temp);

	// GetTempPathW gives back 0 when it fails, and THE SIZE IT NEEDS, more than MAX_PATH, when the folder doesn't fit the buffer (then nothing is written in it):
	// either way there is no folder, and the size is never used as the folder's length (it would read past temp's end). Found 2026-11-23; on Windows 11 a
	// TMP of 304 letters is passed over for TEMP's folder (measured), so this guards what the function's contract allows, not a size seen here.
	return length == 0 || length > MAX_PATH ? std::wstring() : std::wstring(temp, length) + L"AVP_OpenInteng-video-preview";
}

// ONE FILM PER EDITOR (card 2d, cards-after-alpha5.md; the alpha.6 final rounds on b0e2f932 and f881cc47): named for this editor's process, so two editors
// previewing at once (run-shards' shards, the owner's two windows) never write over the film the other is playing; the one playing holds its own open, and
// Windows refused the other's with error 5 when they shared preview.smk. Taken away again by VideoMode_Leave (Mode > Exit, and the editor's end).
std::wstring host::VideoMode_PreviewName()
{
	return L"preview-" + std::to_wstring((unsigned long)GetCurrentProcessId()) + L".smk";
}

bool host::VideoMode_PutPreview(std::vector<uint8_t> const &smk, std::string *why)
{
	std::string notSaid;

	why = why ? why : &notSaid;

	std::wstring const scratch = VideoMode_PreviewFolder();

	if (scratch.empty())
	{
		*why = "Windows gives no temp folder that fits a path";
		return false;
	}

	CreateDirectoryW(scratch.c_str(), nullptr);
	return Smk_Replace(scratch + L"\\" + VideoMode_PreviewName(), smk, why);
}

// A name in the system's own letters (CP_ACP), whole: its size asked first, then made, then checked that no letter was put in as a stand-in ('?'); false otherwise
static bool InSystemLetters(std::wstring const &wide, std::string *narrow)
{
	BOOL stoodIn = FALSE;
	int const bytes = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide.c_str(), -1, nullptr, 0, nullptr, &stoodIn);

	if (bytes <= 1 || stoodIn)
	{
		return false;
	}

	std::string made((size_t)bytes, '\0');

	if (WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide.c_str(), -1, &made[0], bytes, nullptr, &stoodIn) != bytes || stoodIn)
	{
		return false;
	}

	made.resize((size_t)bytes - 1);   // (the end's 0 off)
	*narrow = made;
	return true;
}

bool host::VideoMode_PreviewPlayerPath(std::string *folder, std::string *name, std::string *why)
{
	std::string notSaid;

	why = why ? why : &notSaid;

	if (!folder || !name)
	{
		*why = "no place for the film's path";
		return false;
	}

	std::wstring const scratch = VideoMode_PreviewFolder();

	if (scratch.empty() || !InSystemLetters(scratch, folder) || !InSystemLetters(VideoMode_PreviewName(), name))
	{
		folder->clear();
		name->clear();
		*why = "the temp folder's name can't be said whole in this PC's own letters, which the film player opens it by";
		return false;
	}

	*folder += "\\";
	return true;
}

void host::VideoMode_Leave()
{
	// A FILM BEING SAVED is waited for and taken in as at any other end (Finish: put in place once checked, or its part taken away), so leaving never loses it and
	// never leaves half of one (the owner's Blind Melon film, 2026-11-30: "Open inteng allows you go quit video mode without all data being written"). Before, the
	// job was told to stop and thrown away: a film made whole was never written, and nothing said so. A load or a preview is still stopped and let go
	if (job && job->kind == JobKind::Make && job->saveNumber >= 0)
	{
		Finish();
	}
	else if (job)
	{
		job->stop = true;
		worker.join();
		job.reset();
	}

	FmvPreview_Stop();
	previewStarted = false;   // (Vasquez's read, 11-22: so no preview of another screen's could ever read as this mode's)

	// this editor's preview film taken away, now the player has let it go (card 2d); another editor's is never touched
	std::wstring const previews = VideoMode_PreviewFolder();

	if (!previews.empty())
	{
		DeleteFileW((previews + L"\\" + VideoMode_PreviewName()).c_str());
	}

	heldBytes.reset();
	heldType = nullptr;
	heldInfo = VideoImportInfo();
	heldClip.reset();

	size_t const loaded = view.loadedClips, drawn = view.loadingFrames;

	view = VideoModeView();
	view.loadedClips = loaded;
	view.loadingFrames = drawn;
}

std::string host::VideoMode_StateWords()
{
	char const *const phase = view.phase == VideoModePhase::Empty ? "empty" : (view.phase == VideoModePhase::Loading ? "loading" :
		(view.phase == VideoModePhase::Making ? "making" : "loaded"));
	std::string words = std::string(phase);

	if (view.phase == VideoModePhase::Loading || view.phase == VideoModePhase::Making)
	{
		words += " " + std::to_string((long long)view.percent) + "%";
	}

	words += "; loadedclips " + std::to_string((unsigned long long)view.loadedClips) + "; loadingframes " + std::to_string((unsigned long long)view.loadingFrames);

	if (Held().frameCount > 0)
	{
		words += "; " + view.sourceWords + "; " + view.cutWords + "; volume " + view.volumeWords;
	}

	return words;
}

bool host::VideoMode_Saving()
{
	return job && job->kind == JobKind::Make && job->saveNumber >= 0;
}

std::string host::VideoMode_SavingWords()
{
	if (!VideoMode_Saving())
	{
		return std::string();
	}

	return "FMVs\\" + job->filmName + " (" + std::to_string((long long)job->percent.load()) + "%: " + SaveProgressWords(*job) + ")";
}

void host::VideoMode_StopTheSave()
{
	if (VideoMode_Saving())
	{
		job->stop = true;
		Say("Stopping the save of FMVs\\" + job->filmName);
	}
}

void host::VideoMode_SetSaveStepWatch(const std::function<void(const char *step)> &watch)
{
	saveStepWatch = watch;
}

void host::VideoMode_SetSaveHoldMs(int64_t ms)
{
	saveHoldMs = (int32_t)(ms < 0 ? 0 : (ms > kVideoModeMostSaveHoldMs ? kVideoModeMostSaveHoldMs : ms));
}
