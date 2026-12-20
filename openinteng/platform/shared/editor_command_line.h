// editor_command_line.h: the editor's command line as wide text, the same on every system. Written 2026-12-19 for AVP_OpenInteng (the
// beta.0 plan, piece C: the editor off Windows). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The editor reads its command line as wide text (open_with.h says why main's narrow argv isn't used on Windows: a file's name in letters
// the narrow text can't hold would be changed). On Windows that is the text Windows keeps for it (CommandLineToArgvW). On Linux main's
// argv is the text itself, in UTF-8: each word is read into wide text here, and a word that isn't UTF-8 makes the whole command line
// unreadable, never a different word (Tao 3: what comes from outside is checked before it's used).

#pragma once

// The words of the command line, the program's own name first, count of them in *count; nullptr when it can't be read. argc and argv are
// main's (Windows reads its own text instead). Freed with EditorCommandLine_Free.
wchar_t **EditorCommandLine_Read(int argc, char **argv, int *count);

// Frees what EditorCommandLine_Read gave (nothing for nullptr)
void EditorCommandLine_Free(wchar_t **words);

// One UTF-8 word into wide text, for the Linux side and its test: the wide letters written into out (room for outRoom, the ending zero
// included), true; false, with nothing promised in out, when the bytes aren't UTF-8 (a broken sequence, a letter written longer than it
// needs, a surrogate's number, past U+10FFFF) or don't fit.
bool EditorCommandLine_WordFromUtf8(char const *word, wchar_t *out, unsigned long outRoom);
