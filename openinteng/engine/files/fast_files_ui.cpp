// fast_files_ui.cpp: see fast_files_ui.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "fast_files_ui.h"

#include <windows.h>

#include <memory>
#include <string>
#include <vector>

#include "dialog_box.h"
#include "dialogs.h"
#include "editor_shared.h"    // statusWords, editedLevel, openLevelName, theGameFolder
#include "export_map.h"       // ExportMap_PictureNames: the level's BMPNAMES list
#include "fast_files.h"
#include "level_file.h"       // OpenLevelFile::Level
#include "logstring.h"

#include "RimLoader.h"        // the game's own reader of a RIM
#include "TextureManager.h"   // Tex_Create / Tex_Lock / Tex_Release: a texture for each picture of the conflict window

namespace host
{
	namespace
	{
		struct Session
		{
			std::vector<FastFilePack> packs;
			FastFilePlan plan;
			FastFileEnv env;
			std::unique_ptr<FastFileRun> run;
			bool png = false;
			std::vector<int32_t> pictures;   // the textures of the conflict window's two pictures while it is open

			// the textures made for the window are given back when the answer comes, and in any case when the session ends
			void ReleasePictures()
			{
				for (int32_t one : pictures)
				{
					Tex_Release((texID_t)one);
				}

				pictures.clear();
			}

			~Session()
			{
				ReleasePictures();
			}
		};

		std::unique_ptr<Session> session;

		// The game's own reader decoding one file: every picture on an allowance of its own, so a long run never fills one (rim_loader.h's tool allowance)
		FastFileLook Decode(std::string const &path, bool wantPixels)
		{
			FastFileLook look;
			RimLoaderToolAllowance const allowance;
			RimLoader loader;

			if (!loader.Open(path))
			{
				look.why = RimLoader_ProblemWords(loader.Problem());
				return look;
			}

			uint32_t width = 0, height = 0;

			loader.GetDimensions(width, height);

			if (width == 0 || height == 0 || (uint64_t)width * height > kMostRimPixels)
			{
				look.why = "its size isn't one the game takes";
				return look;
			}

			look.width = width;
			look.height = height;

			if (wantPixels)
			{
				look.bgra.assign((size_t)width * height * 4, 0);

				if (!loader.Decode(look.bgra.data(), width * 4))
				{
					look.why = RimLoader_ProblemWords(loader.Problem());
					look.bgra.clear();
					return look;
				}
			}

			look.ok = true;
			return look;
		}

		FastFileEnv RealEnv()
		{
			FastFileEnv env;

			env.decode = Decode;
			env.freeBytes = [](std::string const &folder) {
				ULARGE_INTEGER free = {};
				int const letters = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, folder.c_str(), -1, nullptr, 0);
				std::wstring wide((size_t)(letters > 0 ? letters : 1), L'\0');

				MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, folder.c_str(), -1, &wide[0], letters);
				return GetDiskFreeSpaceExW(wide.c_str(), &free, nullptr, nullptr) ? (uint64_t)free.QuadPart : 0ull;
			};
			env.stamp = [] {
				SYSTEMTIME now;
				char text[32];

				GetLocalTime(&now);
				snprintf(text, sizeof(text), "%04d%02d%02d-%02d%02d%02d", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
				return std::string(text);
			};
			env.encodePng = [](FastFileLook const &look, std::vector<uint8_t> *png, std::string *why) {
				if (!look.ok || look.bgra.empty())
				{
					*why = "no picture to write";
					return false;
				}

				return FastFile_PngBytes(look.bgra, look.width, look.height, png, why);
			};
			return env;
		}

		// Words cut into lines of at most `width` letters at spaces; a \n in them ends a line
		void Wrap(std::string const &text, size_t width, std::vector<std::string> *lines)
		{
			std::string line;
			std::string word;

			auto putWord = [&]() {
				if (!word.empty() && line.size() + 1 + word.size() > width && !line.empty())
				{
					lines->push_back(line);
					line.clear();
				}

				line += (line.empty() ? "" : " ") + word;
				word.clear();
			};

			for (char c : text)
			{
				if (c == '\n')
				{
					putWord();
					lines->push_back(line);
					line.clear();
				}
				else if (c == ' ')
				{
					putWord();
				}
				else
				{
					word += c;
				}
			}

			putWord();

			if (!line.empty())
			{
				lines->push_back(line);
			}
		}

		// A window of words and buttons: the lines as labels (whole paths), then the extra parts (a check box), then the buttons. Returns the spec; the caller opens it
		DialogFormSpec WordsWindow(std::string const &title, std::vector<std::string> const &lines, std::vector<DialogWidget> const &extras, std::vector<std::pair<std::string, int32_t>> const &buttons)
		{
			DialogFormSpec spec;
			int32_t const lineHeight = 16;
			size_t const most = 34;   // lines shown: the window must fit a 1280 x 720 screen
			int32_t y = 12;

			spec.title = title;
			spec.width = 700;

			for (size_t i = 0; i < lines.size() && i < most; i++)
			{
				DialogWidget label;

				label.type = DialogWidgetType::Label;
				label.text = (i + 1 == most && lines.size() > most) ? "..." : lines[i];
				label.box = { 14, y, 672, lineHeight };
				label.wholePaths = true;
				spec.widgets.push_back(label);
				y += lineHeight;
			}

			y += 8;

			for (DialogWidget extra : extras)
			{
				if (extra.type == DialogWidgetType::Check)
				{
					// a check box draws no words of its own: a small box, and its words as a label 16 to its right (as the other windows of the editor do)
					DialogWidget words;

					words.type = DialogWidgetType::Label;
					words.text = extra.text;
					words.box = { 14 + 16, y, 640, lineHeight };
					extra.text.clear();
					extra.box = { 14, y + 2, 12, 12 };
					spec.widgets.push_back(extra);
					spec.widgets.push_back(words);
				}
				else
				{
					extra.box.y = y;
					spec.widgets.push_back(extra);
				}

				y += 24;
			}

			y += 8;

			int32_t x = 14;

			for (auto const &one : buttons)
			{
				DialogWidget button;

				button.type = DialogWidgetType::Button;
				button.text = one.first;
				button.answer = one.second;
				button.box = { x, y, 150, 22 };
				spec.widgets.push_back(button);
				x += 160;
			}

			spec.height = y + 22 + 14;
			return spec;
		}

		void Go();

		std::string ReportWords(FastFileReport const &r, std::vector<std::string> *lines)
		{
			std::string status = "Fast Files: " + std::to_string((unsigned long long)r.written) + " written, " + std::to_string((unsigned long long)r.skipped) + " skipped, " +
				std::to_string((unsigned long long)r.refused) + " refused" + (r.cancelled ? ", cancelled" : "");

			lines->push_back(r.cancelled ? "Fast Files: cancelled. What was done before:" : "Fast Files: done.");
			lines->push_back(std::to_string((unsigned long long)r.written) + " written (" + std::to_string((unsigned long long)(r.bytesWritten / 1024)) + " KB), " +
				std::to_string((unsigned long long)r.skipped) + " skipped (already there with the same bytes, or the file that was there kept), " + std::to_string((unsigned long long)r.refused) + " refused.");

			if (r.usedLeft || r.usedRight || r.renamed || r.overwritten)
			{
				lines->push_back("Conflicts: use left " + std::to_string((unsigned long long)r.usedLeft) + ", use right " + std::to_string((unsigned long long)r.usedRight) + " (" +
					std::to_string((unsigned long long)r.backups) + " old files kept as .bak), rename " + std::to_string((unsigned long long)r.renamed) + ", overwrite " +
					std::to_string((unsigned long long)r.overwritten) + ".");
			}

			if (session && session->png)
			{
				lines->push_back("PNGs: " + std::to_string((unsigned long long)r.pngs) + " made, " + std::to_string((unsigned long long)r.pngsSkipped) + " not made.");
			}

			for (size_t i = 0; i < r.refusals.size() && i < 14; i++)
			{
				lines->push_back("Refused: " + r.refusals[i]);
			}

			if (r.refusals.size() > 14)
			{
				lines->push_back("... and " + std::to_string((unsigned long long)(r.refusals.size() - 14)) + " more refused (all are in the log).");
			}

			for (std::string const &note : r.notes)
			{
				lines->push_back("Note: " + note);
			}

			return status;
		}

		void Finish()
		{
			std::vector<std::string> lines;
			std::string const status = ReportWords(session->run->Report(), &lines);

			statusWords = status.c_str();   // a copy (status_words.h)

			for (std::string const &line : lines)
			{
				LogString(line);
			}

			for (std::string const &one : session->run->Report().refusals)
			{
				LogString("Fast Files refused: " + one);
			}

			std::vector<std::string> shown;

			for (std::string const &line : lines)
			{
				Wrap(line, 84, &shown);
			}

			Dialogs_Form(WordsWindow("Fast Files", shown, {}, { { "Ok", kDialogOk } }), [](int32_t, std::vector<DialogWidget> const &) {});
			session.reset();
		}

		// A PICTURE FOR THE CONFLICT WINDOW: a game texture made from the pixels the game's own reader gave (blue first, 4 bytes a pixel), shown opaque; -1 when there are
		// none to show (the reader refused the file) or the picture is too big to show here. Given back when the answer comes (Session)
		int32_t const kMostPictureSide = 2048;

		int32_t MakePicture(FastFileLook const &look, std::string const &name)
		{
			if (!look.ok || look.width == 0 || look.height == 0 || look.width > (uint32_t)kMostPictureSide || look.height > (uint32_t)kMostPictureSide ||
				look.bgra.size() != (size_t)look.width * look.height * 4)
			{
				return -1;
			}

			texID_t const made = Tex_Create(name, look.width, look.height, 32, TextureUsage_Normal);
			uint8_t *data = nullptr;
			uint32_t pitch = 0;

			if (made == MISSING_TEXTURE || made > 0x7fffffffu)
			{
				return -1;
			}

			if (!Tex_Lock(made, &data, &pitch) || !data || pitch < look.width * 4)
			{
				Tex_Release(made);
				return -1;
			}

			for (uint32_t y = 0; y < look.height; y++)
			{
				uint8_t *const row = data + (size_t)y * pitch;
				uint8_t const *const from = look.bgra.data() + (size_t)y * look.width * 4;

				for (uint32_t x = 0; x < look.width; x++)
				{
					row[x * 4 + 0] = from[x * 4 + 0];
					row[x * 4 + 1] = from[x * 4 + 1];
					row[x * 4 + 2] = from[x * 4 + 2];
					row[x * 4 + 3] = 255;   // opaque: a picture here is looked at, never blended
				}
			}

			Tex_Unlock(made);
			return (int32_t)made;
		}

		// the box one side's picture is shown in: the picture as big as fits the slot (a whole number of pixels, its sides kept), centred in the slot, its frame (1 pixel) round it
		DialogRect PictureBox(int32_t slotX, int32_t slotY, int32_t slotSide, FastFileLook const &look, int32_t texture)
		{
			if (texture < 0 || look.width == 0 || look.height == 0)
			{
				return { slotX, slotY, slotSide, slotSide };   // none to show: the slot itself, with the words why
			}

			int32_t const inside = slotSide - 2;
			int64_t const w = look.width, h = look.height;
			int64_t const fitW = w >= h ? inside : (int64_t)inside * w / h;
			int64_t const fitH = h >= w ? inside : (int64_t)inside * h / w;
			int32_t const pictureWidth = fitW < 1 ? 1 : (int32_t)fitW;
			int32_t const pictureHeight = fitH < 1 ? 1 : (int32_t)fitH;

			return { slotX + (slotSide - (pictureWidth + 2)) / 2, slotY + (slotSide - (pictureHeight + 2)) / 2, pictureWidth + 2, pictureHeight + 2 };
		}

		// What a conflict's buttons answer (the window's own numbers: Escape, 1, is Cancel)
		int32_t const kAnswerLeft = 11, kAnswerRight = 12, kAnswerRename = 13, kAnswerOverwrite = 14;

		// A CONFLICT: the two pictures side by side on top (the left one what is there already, the right one the pack's), each with where it is from, its size and its
		// dimensions under it, then what the four buttons do, then the buttons. Return is Use left, the one answer that writes nothing; Escape cancels the rest
		void Ask()
		{
			FastFileConflict const &c = session->run->Conflict();

			session->ReleasePictures();

			static unsigned made = 0;

			++made;

			int32_t const textures[2] = { MakePicture(c.left.look, "fast_files_look_" + std::to_string((unsigned long long)made) + "_left"),
				MakePicture(c.right.look, "fast_files_look_" + std::to_string((unsigned long long)made) + "_right") };

			for (int32_t one : textures)
			{
				if (one >= 0)
				{
					session->pictures.push_back(one);
				}
			}

			DialogFormSpec spec;
			int32_t const lineHeight = 16;
			int32_t const slotSide = 258;   // 256 of picture and its frame
			int32_t const slotTop = 26;   // under the title band (a line high) with a gap
			int32_t const slotX[2] = { 14 + (336 - slotSide) / 2, 350 + (336 - slotSide) / 2 };
			FastFileSide const *const sides[2] = { &c.left, &c.right };

			spec.title = "Fast Files: " + c.entry + " is there twice";
			spec.width = 700;
			spec.returnAnswer = kAnswerLeft;

			for (int32_t i = 0; i < 2; i++)
			{
				DialogWidget pic;
				FastFileLook const &look = sides[i]->look;

				pic.type = DialogWidgetType::Picture;
				pic.picture = textures[i];
				pic.box = PictureBox(slotX[i], slotTop, slotSide, look, textures[i]);
				std::vector<std::string> why;

				Wrap(look.ok ? std::string("too big to show here") : std::string("can't show it: ") + look.why, 34, &why);

				for (size_t line = 0; line < why.size(); line++)
				{
					pic.text += (line ? "\n" : "") + why[line];
				}

				spec.widgets.push_back(pic);
			}

			int32_t y = slotTop + slotSide + 4;
			std::vector<std::string> captions[2];

			for (int32_t i = 0; i < 2; i++)
			{
				FastFileSide const &s = *sides[i];

				Wrap(std::string(i == 0 ? "LEFT: " : "RIGHT: ") + s.source, 46, &captions[i]);
				captions[i].push_back(std::to_string((unsigned long long)s.bytes) + " bytes" + (s.look.ok ? ", " + std::to_string(s.look.width) + " x " + std::to_string(s.look.height) : std::string()));
			}

			size_t const captionLines = captions[0].size() > captions[1].size() ? captions[0].size() : captions[1].size();

			for (int32_t i = 0; i < 2; i++)
			{
				for (size_t line = 0; line < captions[i].size(); line++)
				{
					DialogWidget label;

					label.type = DialogWidgetType::Label;
					label.text = captions[i][line];
					label.box = { 14 + i * 336 + 4, y + (int32_t)line * lineHeight, 328, lineHeight };
					label.wholePaths = true;
					spec.widgets.push_back(label);
				}
			}

			y += (int32_t)captionLines * lineHeight + 8;

			std::vector<std::string> help;

			Wrap("Use left: keep the left one, nothing is written. Use right: put the right one in its place (the file that was there is kept as .bak). Rename: write the right one beside it as a _2 name, and the level still uses the old name. Overwrite: use right for this one and for every conflict after it. Escape: stop here.", 84, &help);

			for (std::string const &line : help)
			{
				DialogWidget label;

				label.type = DialogWidgetType::Label;
				label.text = line;
				label.box = { 14, y, 672, lineHeight };
				label.wholePaths = true;
				spec.widgets.push_back(label);
				y += lineHeight;
			}

			y += 8;

			std::pair<char const *, int32_t> const buttons[5] = { { "Use left", kAnswerLeft }, { "Use right", kAnswerRight }, { "Rename", kAnswerRename }, { "Overwrite", kAnswerOverwrite }, { "Cancel", kDialogEscape } };
			int32_t x = 14;

			for (auto const &one : buttons)
			{
				DialogWidget button;

				button.type = DialogWidgetType::Button;
				button.text = one.first;
				button.answer = one.second;
				button.box = { x, y, 128, 22 };
				spec.widgets.push_back(button);
				x += 136;
			}

			spec.height = y + 22 + 14;

			Dialogs_Form(spec, [](int32_t answer, std::vector<DialogWidget> const &) {
				FastFileChoice choice = FastFileChoice::Cancel;

				switch (answer)
				{
					case kAnswerLeft: choice = FastFileChoice::UseLeft; break;
					case kAnswerRight: choice = FastFileChoice::UseRight; break;
					case kAnswerRename: choice = FastFileChoice::Rename; break;
					case kAnswerOverwrite: choice = FastFileChoice::Overwrite; break;
					default: break;
				}

				if (!session || !session->run)
				{
					return;   // the editor closed the session while the window was up (FastFiles_Close)
				}

				session->ReleasePictures();
				session->run->Answer(choice);
				Go();
			});
		}

		void Go()
		{
			for (;;)
			{
				switch (session->run->Next())
				{
					case FastFileRun::Step::Working:
						break;
					case FastFileRun::Step::Asking:
						Ask();
						return;
					case FastFileRun::Step::Done:
						Finish();
						return;
				}
			}
		}
	}

	void FastFiles_Close()
	{
		// the textures of a window still up are given back here, while the renderer is still there, and not at the static's destruction, after it (a review's NOTE)
		session.reset();
	}

	void FastFiles_Start(bool all)
	{
		std::string const gameFolder = theGameFolder;

		if (gameFolder.empty())
		{
			statusWords = "Fast Files: the game's folder isn't known";
			return;
		}

		std::vector<std::string> levelEntries;

		if (!all)
		{
			if (!editedLevel || !editedLevel->Level())
			{
				statusWords = "Fast Files: open a level first";
				return;
			}

			levelEntries = ExportMap_PictureNames(editedLevel->Level());
		}

		session.reset(new Session());
		session->env = RealEnv();

		std::vector<std::string> notPacks;
		std::string why;

		if (!FastFile_ReadPacks(gameFolder, &session->packs, &notPacks, &why))
		{
			statusWords = ("Fast Files: " + why).c_str();
			session.reset();
			return;
		}

		for (std::string const &one : notPacks)
		{
			LogString("Fast Files: not a pack, left alone: " + one);
		}

		session->plan = FastFile_MakePlan(gameFolder, session->packs, all ? FastFileWhat::AllMaps : FastFileWhat::ThisLevel, levelEntries, session->env);

		if (session->plan.items.empty())
		{
			statusWords = all ? "Fast Files: no pack in the game's fastfile folder holds a picture" : "Fast Files: none of this level's pictures is in a pack";
			session.reset();
			return;
		}

		std::vector<std::string> lines;

		Wrap(FastFilePlan_Words(session->plan, false), 84, &lines);

		for (std::string const &one : notPacks)
		{
			Wrap("Not a pack, left alone: " + one, 84, &lines);
		}

		DialogWidget pngBox;

		pngBox.type = DialogWidgetType::Check;
		pngBox.text = "Also make a PNG beside each RIM that is written";
		pngBox.box = { 14, 0, 400, 20 };

		Dialogs_Form(WordsWindow(all ? "Fast Files: Unpack Textures (All maps)" : "Fast Files: Unpack Textures (this level)", lines, { pngBox }, { { "Ok", kDialogOk }, { "Cancel", kDialogEscape } }),
			[](int32_t answer, std::vector<DialogWidget> const &widgets) {
				if (answer != kDialogOk || !session)
				{
					statusWords = "Fast Files: nothing was done";
					session.reset();
					return;
				}

				for (DialogWidget const &w : widgets)
				{
					if (w.type == DialogWidgetType::Check)
					{
						session->png = w.checked;
					}
				}

				session->run.reset(new FastFileRun(session->plan, session->packs, session->env, session->png));
				Go();
			});
	}
}
