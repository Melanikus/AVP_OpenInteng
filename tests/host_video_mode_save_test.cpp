// The test for the Video mode's SAVE SAFEGUARD (openinteng/modes/video/video_mode.cpp, video_make.cpp, openinteng/engine/model/smk_header.cpp). The owner's Blind Melon film, 2026-11-30, the
// words: "Write tests to prevent this", "make a safeguard for it a % screen", "Open inteng allows you go quit video mode without all data being
// written". Written 2026-11-30 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT PROVES, each a check below:
// 1. A film saved is written beside its place first, read back from the disk whole and checked (every frame; exactly the frames made, and exactly the sound the
//    encoder keeps), and only then put in place; the % never reads 100 while the film isn't there, and no part of it is left behind.
// 2. LEAVING THE MODE AT THE WORST MOMENT (the film written beside its place, not yet checked or put there: forced by the step watch, never by chance) never loses
//    the film and never leaves half of one: the leave waits, and the film comes out in place, whole, and said so. RED before: the leave threw the film away unsaid.
// 3. A SAVE STOPPED at that same moment leaves no film and no part, and the film that was there stays byte for byte, said so.
// 4. A cut film, one whose header says more frames than it holds, one with bytes past its last frame and one whose sound packet runs past its frame are each
//    refused on reading back, with the reason in words; the whole one is taken.
//
// The encoder is the real one (avpx dependencies/libsmackerenc, compiled in as the editor holds it); the video is the test's own (tests/video_test_clip.h: 2 s,
// 320 x 180, a tone, made with Media Foundation: each run makes its own clip, and the repository's only video is our own test clip in tests/ffmpeg-hostile, made by verify_videomake, so no game video is ever held); the windows are stand-ins that answer as a user would. Every film goes in the
// test's own folder, which is also the "game folder" whose FMVs\ the Save writes in. Each check's words say what it proves; a non-zero result if any failed.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <atomic>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include <windows.h>

#include <mfapi.h>

#include "dialogs.h"
#include "fmv_preview.h"
#include "smk_header.h"
#include "status_words.h"
#include "video_make.h"
#include "video_mode.h"
#include "video_test_clip.h"

// the editor's own three names video_mode.cpp reads (editor_shared.h; editor_main.cpp holds them in the editor)
StatusWords statusWords;
char theGameFolder[MAX_PATH] = "";
char layoutSettingsFile[MAX_PATH] = "";
void LogString(const std::string &) {}   // the editor's log (avpx logString.cpp): video_mode.cpp writes a line to it when a film comes in silent; these tests do not read it

namespace
{
	int checks = 0;
	int checksFailed = 0;

	// what the stand-in windows were asked, and how to answer them
	host::DialogFormSpec askedForm;
	std::function<void(int32_t, std::vector<host::DialogWidget> const &)> formAnswer;
	std::string askedQuestion;
	std::function<void(bool)> questionAnswer;

	// THE STEP WATCH: the step the save waits at (none: it never waits), whether it got there, and the word that lets it go on. The worker waits at most 20 s, so
	// a test that goes wrong can never hold it for ever
	std::atomic<char const *> holdAt{ nullptr };
	std::atomic<bool> reached{ false };
	std::atomic<bool> release{ false };
	std::vector<std::string> stepsSeen;   // written by the worker only while the test waits on `reached` or a frame; read after the job is taken in
	std::atomic<int> checkedSteps{ 0 };   // how many saves have told the watch "checked" (read while the worker runs)

	// what the stand-in preview was asked (section 5): how many times, the folder and name it would open, and where the one who asked says the film is
	int previewStarts = 0;
	std::string previewFolderAsked;
	std::string previewNameAsked;
	host::VideoFilmFrom previewFromAsked = host::VideoFilmFrom::GameFmvs;

	// a stand-in preview that PLAYS (section 6): while previewPlays is on, Start succeeds and the preview is on until the test says it ended or stops it
	bool previewPlays = false;
	bool previewIsOn = false;
	bool previewHasEnded = false;
}

// (each stand-in gives a window's number, as the openers do: never 0, which means refused, dialogs.h)
static uint32_t standInWindows = 0;

uint32_t host::Dialogs_Form(host::DialogFormSpec const &spec, std::function<void(int32_t, std::vector<host::DialogWidget> const &)> const &then)
{
	askedForm = spec;
	formAnswer = then;
	return ++standInWindows;
}

uint32_t host::Dialogs_Confirm(std::string const &text, std::function<void(bool)> const &then, std::string const &)
{
	askedQuestion = text;
	questionAnswer = then;
	return ++standInWindows;
}

// The preview, a stand-in that keeps what it was asked and then fails as the real one does when its decoder won't open the film (fmv_preview.cpp): with the words that
// name the film where it was said to be (video_words.h VideoWords_Film)
bool host::FmvPreview_Start(std::string const &folder, std::string const &name, host::VideoFilmFrom from, char const *, host::FmvPreviewPlace const &, std::string *words,
	host::FmvPreviewLayer)
{
	previewStarts++;
	previewFolderAsked = folder;
	previewNameAsked = name;
	previewFromAsked = from;

	if (previewPlays)
	{
		previewIsOn = true;
		previewHasEnded = false;

		if (words)
		{
			*words = "Playing " + host::VideoWords_Film(from, name);
		}

		return true;
	}

	if (words)
	{
		*words = "Not played: the decoder would not open " + host::VideoWords_Film(from, name);
	}

	return false;
}

void host::FmvPreview_Stop()
{
	previewIsOn = false;
}

bool host::FmvPreview_On()
{
	return previewIsOn;
}

bool host::FmvPreview_Ended()
{
	return previewIsOn && previewHasEnded;   // (as the real one: a preview that reached its end is still on, its last picture held)
}

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;

	if (!good)
	{
		checksFailed++;
	}
}

static std::string Said()
{
	char const *const words = statusWords;

	return words ? words : "";
}

static void Watch(char const *step)
{
	stepsSeen.push_back(step);
	checkedSteps += strcmp(step, "checked") == 0 ? 1 : 0;

	char const *const at = holdAt.load();

	if (!at || strcmp(at, step) != 0)
	{
		return;
	}

	reached = true;

	for (int waited = 0; waited < 20000 && !release.load(); waited += 5)
	{
		Sleep(5);
	}
}

static bool FileThere(std::string const &path)
{
	return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

static std::vector<uint8_t> ReadAll(std::string const &path)
{
	std::vector<uint8_t> bytes;
	FILE *file = nullptr;

	if (fopen_s(&file, path.c_str(), "rb") == 0 && file)
	{
		uint8_t block[4096];
		size_t got = 0;

		while ((got = fread(block, 1, sizeof(block), file)) > 0)
		{
			bytes.insert(bytes.end(), block, block + got);
		}

		fclose(file);
	}

	return bytes;
}

static bool WriteAll(std::string const &path, std::string const &bytes)
{
	FILE *file = nullptr;

	if (fopen_s(&file, path.c_str(), "wb") != 0 || !file)
	{
		return false;
	}

	bool const written = fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();

	return fclose(file) == 0 && written;
}

// every file in `folder` whose name holds `part`
static int FilesNamed(std::string const &folder, std::string const &part)
{
	WIN32_FIND_DATAA found;
	HANDLE const search = FindFirstFileA((folder + "*").c_str(), &found);
	int count = 0;

	if (search == INVALID_HANDLE_VALUE)
	{
		return 0;
	}

	do
	{
		count += strstr(found.cFileName, part.c_str()) ? 1 : 0;
	} while (FindNextFileA(search, &found));

	FindClose(search);
	return count;
}

// the engine's frames run until its view reaches `phase` (and no job is going), at most `ms`; *mostWithoutFilm the highest % the view showed while `film` wasn't there
static bool WaitFor(host::VideoModePhase phase, int ms, std::string const &film = std::string(), int32_t *mostWithoutFilm = nullptr)
{
	for (int waited = 0; waited <= ms; waited += 10)
	{
		host::VideoMode_Frame();

		host::VideoModeView const &view = host::VideoMode_View();

		if (mostWithoutFilm && !film.empty() && !FileThere(film) && view.percent > *mostWithoutFilm)
		{
			*mostWithoutFilm = view.percent;
		}

		if (view.phase == phase)
		{
			return true;
		}

		Sleep(10);
	}

	return false;
}

// Save pressed and `typed` answered Ok in its number box (typing makes no row picked: dialog_box.h); a question that follows answered `yes`
static bool SaveAs(std::string const &typed, bool yes)
{
	askedQuestion.clear();
	questionAnswer = nullptr;

	if (!host::VideoMode_Press("Save") || askedForm.widgets.size() < 2 || !formAnswer)
	{
		return false;
	}

	std::vector<host::DialogWidget> widgets = askedForm.widgets;

	widgets[1].selected = -1;
	widgets[1].text = typed;
	formAnswer(host::kDialogOk, widgets);

	if (questionAnswer)
	{
		questionAnswer(yes);
	}

	return true;
}

// a film read back as the game will find it
static bool Whole(std::vector<uint8_t> const &film, model::SmkContents *got, std::string *why)
{
	return !film.empty() && model::SmkFile_Check(film.data(), film.size(), got, why);
}

// a film that must be refused on reading it back, with `wanted` in its words (null: any words): read first, then checked (one call can't do both in its own words:
// C++ leaves the order of a call's arguments open, so its message could show the words of before)
static void CheckRefused(std::vector<uint8_t> const &film, char const *wanted, std::string const &what)
{
	model::SmkContents got;
	std::string refusal;
	bool const taken = Whole(film, &got, &refusal);

	Check(!taken && !refusal.empty() && (!wanted || refusal.find(wanted) != std::string::npos), what + ": refused, \"" + refusal + "\"");
}

static bool Load(std::wstring const &clip)
{
	return host::VideoMode_Dropped({ clip }, 1) && WaitFor(host::VideoModePhase::Loaded, 30000);
}

int main()
{
	puts("host_video_mode_save_test: the Video mode's Save, written beside its place, checked, then put there; never lost or half written on leaving");

	wchar_t temp[MAX_PATH] = {};

	if (GetTempPathW(MAX_PATH, temp) == 0)
	{
		puts("  FAILED  no temporary folder");
		return 1;
	}

	// A folder of this run's own. Its name is the process's number, and Windows gives a number out again: a folder an earlier run left (it ended
	// early, or was run before the clean-up at the end below was added, 2026-12-21) can have the same name, so the next free name is taken
	// (until then this failed "the test's folders can't be made" whenever two runs' numbers met)
	std::wstring folder;

	for (int attempt = 0; attempt < 100 && folder.empty(); attempt++)
	{
		std::wstring const tried = std::wstring(temp) + L"host_video_mode_save_test_" + std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(attempt);

		if (CreateDirectoryW(tried.c_str(), nullptr))
		{
			folder = tried;
		}
		else if (GetLastError() != ERROR_ALREADY_EXISTS)
		{
			break;
		}
	}

	// The run's folder goes when main ends, whichever way it ends (a return below that gives up early too), with what was made in it. The end of main
	// removes it itself first, to say so if it can't; this is for every other way out.
	struct FolderGoesAtEnd
	{
		std::wstring path;

		~FolderGoesAtEnd()
		{
			if (!path.empty())
			{
				std::error_code ignored;
				std::filesystem::remove_all(path, ignored);
			}
		}
	} const folderGoes{ folder };

	std::wstring const clip = folder + L"\\clip.mp4";

	if (folder.empty() || !CreateDirectoryW((folder + L"\\FMVs").c_str(), nullptr))
	{
		puts("  FAILED  the test's folders can't be made");
		return 1;
	}

	Check(WideCharToMultiByte(CP_ACP, 0, folder.c_str(), -1, theGameFolder, MAX_PATH, nullptr, nullptr) > 0, "the test's folder is the game folder the Save writes in");

	std::string const films = std::string(theGameFolder) + "\\FMVs\\";

	bool const com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
	bool const on = SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_NOSOCKET));
	std::string why;
	bool const made = on && TestClip_Make(clip, MFVideoFormat_H264, 320, 180, 30, 60, true, [](uint32_t, uint8_t *pixels) { TestClip_Fill(pixels, 320, 0, 180, 255, 0, 0); }, &why);

	Check(made, "the test's clip is made with Media Foundation (" + why + ")");
	Check(Load(clip), "the clip is read and held (" + Said() + ")");
	host::VideoMode_SetSaveStepWatch(Watch);

	// ---- 1. A WHOLE SAVE: written beside, read back, checked, then put in place; the % at 100 only once it is there
	puts("1. A whole save (message417, no film there):");
	{
		std::string const film = films + "message417.smk";
		int32_t mostWithoutFilm = -1;

		stepsSeen.clear();
		reached = false;
		release = false;
		holdAt = "checked";   // checked, not yet in place: the % must not read 100 yet

		bool const started = SaveAs("417", true);
		bool const saving = host::VideoMode_Saving();

		Check(started && saving, "Save as 417 starts a save, and the engine says a film is being saved (" + host::VideoMode_SavingWords() + ")");

		for (int waited = 0; waited < 30000 && !reached.load(); waited += 10)
		{
			host::VideoMode_Frame();
			Sleep(10);
		}

		host::VideoMode_Frame();

		int32_t const atChecked = host::VideoMode_View().percent;
		std::string const words = host::VideoMode_View().progressWords;
		bool const filmThen = FileThere(film);

		Check(reached.load() && atChecked < 100 && !filmThen, "checked but not yet in place: the % reads " + std::to_string(atChecked) + ", under 100, and no film is there yet");
		Check(words == "checked: putting it in place", "and the % view says so: \"" + words + "\"");
		release = true;
		holdAt = nullptr;

		bool const ended = WaitFor(host::VideoModePhase::Loaded, 60000, film, &mostWithoutFilm);
		std::vector<uint8_t> const bytes = ReadAll(film);
		model::SmkContents got;
		std::string refusal;
		bool const whole = Whole(bytes, &got, &refusal);

		Check(ended && !host::VideoMode_Saving(), "the save ends, and nothing is being saved after it");
		Check(whole, "FMVs\\message417.smk is there and whole, read back as the game reads it (" + refusal + ")");
		Check(got.frames == 30, "it holds the cut's 30 frames, 2 s at 15 a second (" + std::to_string(got.frames) + ")");
		Check(got.soundBytes == host::VideoMake_FilmSoundBytes(30, 44100), "and exactly the sound the encoder keeps of the clip's 2 s at 22050 Hz (" +
			std::to_string((unsigned long long)got.soundBytes) + " bytes, wanted " + std::to_string((unsigned long long)host::VideoMake_FilmSoundBytes(30, 44100)) + ")");
		Check(mostWithoutFilm < 100, "the % never read 100 while the film wasn't in place (at most " + std::to_string(mostWithoutFilm) + "%)");
		Check(host::VideoMode_View().percent == 100 && Said().find("Saved FMVs\\message417.smk") == 0, "then the % reads 100, and the words say it is saved: \"" + Said() +
			"\" (" + std::to_string(host::VideoMode_View().percent) + "%)");
		Check(Said().find("checked") != std::string::npos, "the words say it was checked (\"" + Said() + "\")");
		Check(stepsSeen.size() == 3 && stepsSeen[0] == "encoded" && stepsSeen[1] == "written" && stepsSeen[2] == "checked",
			"its steps in order: encoded, written (beside its place), checked (" + std::to_string(stepsSeen.size()) + " seen)");
		Check(FilesNamed(films, ".part-") == 0, "no part of it is left beside it");
	}

	// ---- 2. LEAVING AT THE WORST MOMENT: the film written beside its place, not yet checked or in place, and the mode left (Mode > Exit, or the editor closing)
	puts("2. The mode left while the film is written but not yet checked (message418):");
	{
		std::string const film = films + "message418.smk";

		reached = false;
		release = false;
		holdAt = "written";
		Check(SaveAs("418", true), "Save as 418 starts a save");

		for (int waited = 0; waited < 30000 && !reached.load(); waited += 10)
		{
			Sleep(10);
		}

		Check(reached.load(), "the save got to its worst moment: written beside its place, not yet checked");
		Check(host::VideoMode_Saving(), "a film is being saved then (so the screen asks before leaving)");

		// the leave, while the save is held there; the save is let go on a little later, from another thread, as the disk would let it go on
		std::thread later([] { Sleep(300); release = true; });

		host::VideoMode_Leave();
		release = true;
		later.join();
		holdAt = nullptr;

		std::vector<uint8_t> const bytes = ReadAll(film);
		model::SmkContents got;
		std::string refusal;
		bool const whole = Whole(bytes, &got, &refusal);

		Check(whole && got.frames == 30, "after the leave, FMVs\\message418.smk is in place and whole, 30 frames (" + refusal + ")");
		Check(Said().find("Saved FMVs\\message418.smk") == 0, "and the status line says it was saved (\"" + Said() + "\")");
		Check(FilesNamed(films, ".part-") == 0, "no part of it is left beside it");
		Check(!host::VideoMode_Saving(), "nothing is being saved after the leave");
	}

	// ---- 3. A SAVE STOPPED at that same moment, over a film there: no film made, no part left, the film there kept byte for byte
	puts("3. A save stopped while written but not yet checked, over a film there (message419):");
	{
		std::string const film = films + "message419.smk";
		std::string const old = "the owner's own film 419, as it was";

		Check(WriteAll(film, old), "a film of his is there as message419.smk");
		Check(Load(clip), "the clip is read and held again (the leave let it go)");
		reached = false;
		release = false;
		holdAt = "written";
		Check(SaveAs("419", true) && askedQuestion.find("is there already") != std::string::npos, "Save as 419 asks before replacing his film, and Yes starts the save");

		for (int waited = 0; waited < 30000 && !reached.load(); waited += 10)
		{
			Sleep(10);
		}

		Check(reached.load(), "the save got to its worst moment: written beside his film, not yet checked");
		Check(host::VideoMode_Press("Cancel"), "Cancel is taken while it is saved");
		release = true;
		holdAt = nullptr;

		bool const ended = WaitFor(host::VideoModePhase::Loaded, 30000);
		std::vector<uint8_t> const kept = ReadAll(film);

		Check(ended, "the stopped save ends");
		Check(std::string(kept.begin(), kept.end()) == old, "his film there is as it was, byte for byte");
		Check(FilesNamed(films, ".part-") == 0, "no part of the stopped film is left beside it");
		Check(FilesNamed(films + "backup\\", "message419") == 0, "and no backup of his was needed: nothing replaced it");
		Check(Said() == "Not saved: stopped; FMVs\\message419.smk kept as it was", "said so: \"" + Said() + "\"");
	}

	// ---- 3b. STOPPED AFTER ITS LAST STOP CHECK (the NIT 1 on 912294c2): "Stop the save" (or Cancel) pressed once the job has checked the film and ended, before
	// the editor's thread has taken its end in. The film there must stay as it was, as the window says; it was put in place, saying Saved
	puts("3b. A save stopped after it was checked, before it was put in place (message419):");
	{
		std::string const film = films + "message419.smk";
		std::string const old = "the owner's own film 419, as it was";
		int const checkedBefore = checkedSteps.load();

		Check(WriteAll(film, old), "his film 419 is there as it was");
		Check(SaveAs("419", true), "Save as 419 again, Yes to replace it");

		// no frame is run here, so the job's end can't be taken in: once it has said "checked" its last steps are one stop check and its end (200 ms is ample)
		for (int waited = 0; waited < 30000 && checkedSteps.load() == checkedBefore; waited += 10)
		{
			Sleep(10);
		}

		Sleep(200);

		bool const saw = checkedSteps.load() > checkedBefore;
		bool const pressed = host::VideoMode_Press("Cancel");
		bool const ended = WaitFor(host::VideoModePhase::Loaded, 30000);
		std::vector<uint8_t> const kept = ReadAll(film);

		Check(saw && pressed && ended, "checked, then Cancel before its end is taken in, then it ends");
		Check(std::string(kept.begin(), kept.end()) == old, "his film there is as it was, byte for byte");
		Check(FilesNamed(films, ".part-") == 0, "no part of it is left beside it");
		Check(Said() == "Not saved: stopped; FMVs\\message419.smk kept as it was", "said so: \"" + Said() + "\"");
	}

	// ---- 4. A CUT OR LYING FILM, refused on reading it back, with the reason in words
	puts("4. A cut or lying film, read back:");
	{
		std::vector<uint8_t> const good = ReadAll(films + "message417.smk");
		model::SmkContents got;
		std::string refusal;
		bool const taken = Whole(good, &got, &refusal);

		Check(taken, "the whole film is taken (" + refusal + ")");
		Check(good.size() > 2000, "the film to spoil is a real one (" + std::to_string((unsigned long long)good.size()) + " bytes)");

		if (good.size() > 2000)
		{
			CheckRefused(std::vector<uint8_t>(good.begin(), good.begin() + (long)(good.size() - 1)), "cut short", "one byte short");
			CheckRefused(std::vector<uint8_t>(good.begin(), good.begin() + (long)(good.size() / 2)), "cut short", "cut at half");

			std::vector<uint8_t> more = good;

			more.push_back(0);
			CheckRefused(more, "past its last frame", "a byte past its last frame");

			// its header says one frame more than it holds (frames at +12)
			std::vector<uint8_t> lying = good;

			lying[12] = (uint8_t)(lying[12] + 1);
			CheckRefused(lying, nullptr, "a header saying 31 frames over 30");

			// frame 2's sound packet (frame 1 holds the palette; frame 2 has none, so its sound packet's length is its first 4 bytes) made longer than its frame
			uint64_t const frames = 30, tables = 104 + frames * 5 + ((uint32_t)good[52] | ((uint32_t)good[53] << 8) | ((uint32_t)good[54] << 16) | ((uint32_t)good[55] << 24));
			uint32_t const frame0 = ((uint32_t)good[104] | ((uint32_t)good[105] << 8) | ((uint32_t)good[106] << 16) | ((uint32_t)good[107] << 24)) & ~3u;
			size_t const packet = (size_t)(tables + frame0);
			std::vector<uint8_t> overlong = good;

			Check(packet + 4 < good.size(), "frame 2 starts inside the film");

			if (packet + 4 < good.size())
			{
				overlong[packet + 3] = 0x7f;   // the length's top byte: far past the frame
				CheckRefused(overlong, "frame 2 of 30", "frame 2's sound packet saying more than its frame");
			}
		}

		refusal.clear();

		bool const none = model::SmkFile_Check(nullptr, 0, &got, &refusal);

		Check(!none && !refusal.empty(), "no bytes at all: refused, \"" + refusal + "\"");
	}

	// ---- 5. PREVIEW'S FILM, NAMED WHERE IT IS (2026-12-21): the film Preview makes is put in the temp folder (video_mode.h VideoMode_PreviewFolder), never in FMVs, and
	// the preview is told so. A preview that could not start said before "the decoder would not open FMVs\preview-<n>.smk", a file that never was there
	puts("5. Preview's film, named where it is when it can't be played:");
	{
		host::VideoMode_SetPreviewPlace([](int32_t *x, int32_t *y, int32_t *width, int32_t *height)
		{
			*x = 0;
			*y = 0;
			*width = 320;
			*height = 240;
			return true;
		});

		int const startsBefore = previewStarts;
		bool const pressed = host::VideoMode_Press("Preview");

		for (int waited = 0; waited < 60000 && previewStarts == startsBefore; waited += 10)
		{
			host::VideoMode_Frame();
			Sleep(10);
		}

		std::string const wantedName = "preview-" + std::to_string((unsigned long)GetCurrentProcessId()) + ".smk";
		std::string const said = Said();

		Check(pressed && previewStarts == startsBefore + 1, "Preview makes its film and asks the preview to play it, once");
		Check(previewFromAsked == host::VideoFilmFrom::PreviewTemp, "the preview is told the film is Preview's own, in the temp folder");
		Check(previewNameAsked == wantedName && previewFolderAsked.find("AVP_OpenInteng-video-preview") != std::string::npos,
			"the film asked for is " + wantedName + " in the temp folder's AVP_OpenInteng-video-preview (asked: " + previewNameAsked + ")");
		Check(FileThere(previewFolderAsked + previewNameAsked), "and that film is really there");
		Check(said == "Not previewed: Not played: the decoder would not open the preview film " + wantedName + " in the temp folder",
			"the words name the film where it is: \"" + said + "\"");
		Check(said.find("FMVs") == std::string::npos, "...and never FMVs, where it never was");
		Check(said.find("AVP_OpenInteng-video-preview") == std::string::npos && said.find(":\\") == std::string::npos && said.find("/") == std::string::npos,
			"...and no folder's path is said (a temp folder's path holds the user's own name)");
		host::VideoMode_SetPreviewPlace(nullptr);
	}

	// ---- 6. A PREVIEW THAT REACHES ITS END SAYS SO (2026-12-21). It is still "on" then (its last picture is held, Preview's button reads Preview again), and the status line said "Previewing what
	// the game will play: ..." for as long as nobody spoke, though nothing played. Now the first frame that finds it ended says "Preview ended" in the place of those words (as "Preview stopped"
	// does for a stop), once, and never over words someone else said since
	puts("6. A preview that reaches its end:");
	{
		host::VideoMode_SetPreviewPlace([](int32_t *x, int32_t *y, int32_t *width, int32_t *height)
		{
			*x = 0;
			*y = 0;
			*width = 320;
			*height = 240;
			return true;
		});

		previewPlays = true;

		int const startsBefore = previewStarts;
		bool const pressed = host::VideoMode_Press("Preview");

		for (int waited = 0; waited < 60000 && previewStarts == startsBefore; waited += 10)
		{
			host::VideoMode_Frame();
			Sleep(10);
		}

		std::string const playing = Said();

		Check(pressed && previewStarts == startsBefore + 1 && playing.find("Previewing what the game will play: ") == 0, "Preview plays, and the words say so: \"" + playing + "\"");
		Check(host::VideoMode_Previewing(), "the button reads Stop while it plays");

		// frames while it plays: the words stay
		for (int i = 0; i < 5; i++)
		{
			host::VideoMode_Frame();
		}

		Check(Said() == playing, "while it plays the words are not touched");

		// it reaches its end: still on, ended
		previewHasEnded = true;
		host::VideoMode_Frame();

		std::string const ended = Said();

		Check(!host::VideoMode_Previewing(), "at its end the button reads Preview again");
		Check(ended.find("Preview ended") == 0, "the words say it ended: \"" + ended + "\"");
		Check(ended.find("Previewing") == std::string::npos, "...and no longer say it is previewing");

		// once: another frame changes nothing
		host::VideoMode_Frame();
		Check(Said() == ended, "the words are said once, and stay");

		// the preview is stopped from outside after it ended (the level opened again): the words are not turned into "stopped"
		host::FmvPreview_Stop();
		host::VideoMode_Frame();
		Check(Said() == ended, "stopped from outside after its end: the words are left as they are");

		// someone else spoke before the end: the words are theirs, and are left alone
		previewStarts = 0;

		bool const again = host::VideoMode_Press("Preview");

		for (int waited = 0; waited < 60000 && previewStarts == 0; waited += 10)
		{
			host::VideoMode_Frame();
			Sleep(10);
		}

		Check(again && Said().find("Previewing what the game will play: ") == 0, "Preview played again: \"" + Said() + "\"");
		host::VideoMode_Press("Fit");   // a press that says something of its own

		std::string const spoken = Said();

		previewHasEnded = true;
		host::VideoMode_Frame();
		Check(Said() == spoken && spoken.find("Previewing") == std::string::npos, "words someone else said since are left alone when it ends: \"" + Said() + "\"");

		host::FmvPreview_Stop();
		previewPlays = false;
		host::VideoMode_SetPreviewPlace(nullptr);
	}

	host::VideoMode_SetSaveStepWatch(nullptr);
	host::VideoMode_Leave();

	if (on)
	{
		MFShutdown();
	}

	if (com)
	{
		CoUninitialize();
	}

	// The run's folder goes, with what it made in it, so runs don't pile up in the temporary folder (remove_all takes a link away without going through it)
	std::error_code removeFailed;
	std::filesystem::remove_all(folder, removeFailed);

	if (removeFailed)
	{
		printf("  (the test's folder could not be removed: %s)\n", removeFailed.message().c_str());
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
