// crash_report_linux.h: what the Linux editor leaves behind when it dies on a signal. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHY. On Windows the game's crash filter writes "crash: code ... at ..." and the places on the stack into the run's log (avpx logString.cpp, log_files.h). On Linux nothing did: a segfault
// ended the program with the shell's "Segmentation fault" and the log had nothing. This is the Linux twin: when the editor gets SIGSEGV, SIGBUS, SIGFPE, SIGILL or SIGABRT it writes the
// same kind of lines (the line format is in docs/CRASH-RECORD-FORMAT.md), then lets the signal do what it would have done, so the exit status is the signal's.
//
// WHAT THE HANDLER MAY DO. It runs in the middle of a program that has just gone wrong, so it uses only the calls POSIX allows in a signal handler (write, open, read, close, raise,
// sigaction, getpid): no malloc, no printf, no std::string, no lock. Everything it needs is set aside at start, in static memory: the text it builds, the copy of /proc/self/maps it
// reads, an alternate stack (so a stack overflow is still reported), and the second descriptor of the log, opened BEFORE any crash. The one library call it makes that is not on POSIX's
// list is glibc's backtrace(); it is called once at start so that its library is loaded and it asks for no memory when it matters.
//
// NO PRIVATE WORDS. A place is a file name and a distance into it, never a folder (the folder holds the user's name). The level and the screen are names with no path.
//
// THE LEVEL ON DISK IS NOT TOUCHED: the handler saves nothing, deletes nothing and renames nothing.
#ifndef OPENINTENG_CRASH_REPORT_LINUX_H
#define OPENINTENG_CRASH_REPORT_LINUX_H

namespace host
{
	// Sets the handlers for SIGSEGV, SIGBUS, SIGFPE, SIGILL and SIGABRT, once (a second call does nothing), and the alternate stack of the calling thread. Each handler that was there
	// before is kept and called after ours has written its lines.
	void CrashReport_Install();

	// The path is the editor's own (the game's save folder, judged usable by the game before any log is made, and the log's file name: oom_guard_linux.cpp, OomGuard_LogTo), not a name from outside.
	// Opens the descriptor the lines go to: path, with O_WRONLY | O_APPEND | O_NOFOLLOW, and only when it is a plain file. Gives back true when the descriptor is open. On false the
	// reason is in *why (a short plain sentence, static text): the crash lines then go to the error output only.
	bool CrashReport_SetLog(char const *path, char const **why);

	// The log's own lines that are still waiting in memory (the lines just before a crash) are written by a thread of the game's log, which the handler cannot do itself (it may take no
	// lock). That thread waits on a pipe: the handler writes one byte to wakeDescriptor, then waits up to 300 milliseconds for one byte on answerDescriptor, and only then writes its own
	// lines, so the log's lines come before the crash lines. Both descriptors are kept open for good. With none set (or a thread that never answers) the handler goes on alone.
	void CrashReport_SetFlusher(int wakeDescriptor, int answerDescriptor);

	// The editor closing ITSELF on purpose (out of memory, an edit it could not undo: oom_guard_linux.cpp), with its words for the player: they are written into the log and onto the error output the
	// way the record is, after the log's own waiting lines (the flusher thread is woken first), with no memory asked for and no lock taken. It does not end the program: the caller does, with exit 3.
	void CrashReport_CloseOnPurpose(char const *words);

	// The build's words (its commit) for the record's third line, and the open level's name and the screen's name for the fourth. Only names: a path is cut to the part after its
	// last '/'. Each is kept in a fixed place, written whole into the spare copy before the handler is told to read it, so a crash in the middle of an update still reads a whole text.
	void CrashReport_SetBuild(char const *words);
	void CrashReport_SetOpen(char const *level, char const *screen);

	// For a thread the editor starts (a std::thread or a pthread): called FIRST THING on that thread, it gives the thread an alternate stack of its own (the main thread's is made by
	// CrashReport_Install), so that a stack overflow on it is reported as the main thread's is: the handler runs on that stack, not on the one that is full. The stack is taken from the system
	// here and given back when the thread ends. Does nothing for a thread that has an alternate stack already. Without the call a crash on the thread is still reported, except a stack overflow.
	void CrashReport_ThisThread();

#ifdef OI_CRASH_TEST
	// TEST BUILDS ONLY: the most letters of /proc/self/maps the handler keeps (0: the usual), to show what a record says when that text was cut
	void CrashReport_ShortMapsForTest(unsigned long most);

	// TEST BUILDS ONLY: when on, the handler itself crashes (a write through a null pointer) right after it has written the first line, to show that a crash inside it ends the program at once
	void CrashReport_CrashInTheHandler(bool on);

	// TEST BUILDS ONLY (CMake -DOI_CRASH_TEST=ON; a release build does not have it): crashes the program on purpose, kind 0 a write through a null pointer, 1 abort(), 2 a division by zero, 3 an endless
	// recursion, 4 a null write on a second thread. It does not come back.
	void CrashReport_CrashNow(int kind);
#endif
}

#endif
