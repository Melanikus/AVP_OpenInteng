// x11_drop_send.cpp: drops files on a window that is not shown, the way a file manager does (written 2026-12-20 for AVP_OpenInteng, plain Xlib and nothing else).
//
//   x11_drop_send window=<the window's number> <what to drop> ...
//
// WHAT TO DROP, each given as many times as wanted, in order (each is one line of the list the window is given, text/uri-list):
//   file=<a plain file name>   becomes file://<the name with its odd letters written %XX>
//   uri=<the line itself>      is sent as it stands, so a hostile line can be tried (file://other-computer/x, file:///a%00b ...)
// HOW THE DRAG BEHAVES (all optional):
//   incr      the list is given in pieces (INCR), which the window refuses
//   silent    the list is never given when asked for (the window lets it go after a few seconds)
//   text      the drag offers only text/plain and no files
//   version=N the protocol version the drag says (default 5)
// The window is named by its NUMBER (the editor and the game say it when they open it: "[window] X11 window 6291458 opened"), and never by a title: other people's runs share the X server, and a drop
// must reach only the one run being tested. The window need not be on a screen (a hidden run's never is): XDND sends its messages to the window itself.
// Says on stdout what the window answered: its answer to the position (accepted or not), whether it asked for the list, and whether its XdndFinished said it took the files. Exit 0 when the window
// finished the drop (taken or refused: what the editor then says is in the editor's own log), 2 for bad words, 3 when that window does not say it takes files, 4 when it never finished.

#include <X11/Xatom.h>
#include <X11/Xlib.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <string>
#include <vector>

namespace
{
	Display *display = nullptr;
	Atom statusAtom, finishedAtom, uriList, incrAtom;
	int answeredPosition = -1;   // the window's XdndStatus: 1 yes, 0 no, -1 none came
	int finishedTook = -1;       // its XdndFinished: 1 took the files, 0 did not, -1 none came
	int requests = 0;            // how many times it asked for the list
	std::string list;            // the list given when asked
	bool giveIncr = false;
	bool stayQuiet = false;

	// An X error is said with its request and the number it was about, and the program goes on (a window that is not there is then told as "does not say it takes files")
	int errors = 0;

	int OnError(Display *, XErrorEvent *error)
	{
		errors++;
		fprintf(stderr, "x11_drop_send: X error %d for request %d (minor %d) on resource %lu\n", (int)error->error_code, (int)error->request_code, (int)error->minor_code, (unsigned long)error->resourceid);
		return 0;
	}

	double Now()
	{
		timespec t;

		clock_gettime(CLOCK_MONOTONIC, &t);
		return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
	}

	std::string Encoded(const std::string &name)
	{
		static const char hex[] = "0123456789ABCDEF";
		std::string out = "file://";

		for (unsigned char c : name)
		{
			if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '/' || c == '.' || c == '-' || c == '_')
			{
				out.push_back((char)c);
			}
			else
			{
				out.push_back('%');
				out.push_back(hex[c >> 4]);
				out.push_back(hex[c & 15]);
			}
		}

		return out;
	}

	void Send(Window to, Atom kind, long a, long b, long c, long d, long e)
	{
		XEvent message;

		memset(&message, 0, sizeof(message));
		message.xclient.type = ClientMessage;
		message.xclient.display = display;
		message.xclient.window = to;
		message.xclient.message_type = kind;
		message.xclient.format = 32;
		message.xclient.data.l[0] = a;
		message.xclient.data.l[1] = b;
		message.xclient.data.l[2] = c;
		message.xclient.data.l[3] = d;
		message.xclient.data.l[4] = e;
		XSendEvent(display, to, False, NoEventMask, &message);
		XFlush(display);
	}

	// What the window says to us, and its request for the list
	void Hear()
	{
		while (XPending(display) > 0)
		{
			XEvent event;

			XNextEvent(display, &event);

			if (event.type == ClientMessage && event.xclient.message_type == statusAtom)
			{
				answeredPosition = (int)(event.xclient.data.l[1] & 1);
			}
			else if (event.type == ClientMessage && event.xclient.message_type == finishedAtom)
			{
				finishedTook = (int)(event.xclient.data.l[1] & 1);
			}
			else if (event.type == SelectionRequest && !stayQuiet)
			{
				XSelectionRequestEvent const &ask = event.xselectionrequest;
				XSelectionEvent answer;

				requests++;
				memset(&answer, 0, sizeof(answer));
				answer.type = SelectionNotify;
				answer.display = display;
				answer.requestor = ask.requestor;
				answer.selection = ask.selection;
				answer.target = ask.target;
				answer.time = ask.time;
				answer.property = None;

				if (ask.target == uriList)
				{
					if (giveIncr)
					{
						long const size = 100;

						XChangeProperty(display, ask.requestor, ask.property, incrAtom, 32, PropModeReplace, (const unsigned char *)&size, 1);
					}
					else
					{
						XChangeProperty(display, ask.requestor, ask.property, uriList, 8, PropModeReplace, (const unsigned char *)list.data(), (int)list.size());
					}

					answer.property = ask.property;
				}

				XSendEvent(display, ask.requestor, False, NoEventMask, (XEvent *)&answer);
				XFlush(display);
			}
			else if (event.type == SelectionRequest)
			{
				requests++;   // asked, and left unanswered on purpose
			}
		}
	}

	// Waits up to `seconds` for `*what` to leave -1
	void WaitFor(const int *what, double seconds)
	{
		double const start = Now();

		while (Now() - start < seconds && *what == -1)
		{
			Hear();
			usleep(5000);
		}
	}
}

int main(int argc, char **argv)
{
	unsigned long windowNumber = 0;
	bool offerText = false;
	int version = 5;
	std::vector<std::string> lines;

	for (int i = 1; i < argc; i++)
	{
		std::string const arg = argv[i];

		if (arg.compare(0, 7, "window=") == 0)
		{
			windowNumber = strtoul(arg.c_str() + 7, nullptr, 10);
		}
		else if (arg.compare(0, 5, "file=") == 0)
		{
			lines.push_back(Encoded(arg.substr(5)));
		}
		else if (arg.compare(0, 4, "uri=") == 0)
		{
			lines.push_back(arg.substr(4));
		}
		else if (arg == "incr")
		{
			giveIncr = true;
		}
		else if (arg == "silent")
		{
			stayQuiet = true;
		}
		else if (arg == "text")
		{
			offerText = true;
		}
		else if (arg.compare(0, 8, "version=") == 0)
		{
			version = atoi(arg.c_str() + 8);
		}
		else
		{
			fprintf(stderr, "x11_drop_send: I don't know \"%s\"\n", arg.c_str());
			return 2;
		}
	}

	if (windowNumber == 0 || (lines.empty() && !offerText))
	{
		fprintf(stderr, "x11_drop_send: window=<number> and at least one file= or uri= are needed\n");
		return 2;
	}

	for (size_t i = 0; i < lines.size(); i++)
	{
		list += lines[i] + "\r\n";
	}

	display = XOpenDisplay(nullptr);

	if (display == nullptr)
	{
		fprintf(stderr, "x11_drop_send: no X server (DISPLAY)\n");
		return 2;
	}

	XSetErrorHandler(OnError);

	Window const target = (Window)windowNumber;
	Atom const aware = XInternAtom(display, "XdndAware", False);
	Atom const enter = XInternAtom(display, "XdndEnter", False);
	Atom const position = XInternAtom(display, "XdndPosition", False);
	Atom const drop = XInternAtom(display, "XdndDrop", False);
	Atom const selection = XInternAtom(display, "XdndSelection", False);
	Atom const actionCopy = XInternAtom(display, "XdndActionCopy", False);
	Atom const textPlain = XInternAtom(display, "text/plain", False);

	statusAtom = XInternAtom(display, "XdndStatus", False);
	finishedAtom = XInternAtom(display, "XdndFinished", False);
	uriList = XInternAtom(display, "text/uri-list", False);
	incrAtom = XInternAtom(display, "INCR", False);

	// the window must say it takes files (and it must be a window at all: an X error here ends the program, which is the right end for a wrong number)
	Atom type = None;
	int format = 0;
	unsigned long count = 0, after = 0;
	unsigned char *data = nullptr;
	bool takes = false;

	if (XGetWindowProperty(display, target, aware, 0, 1, False, AnyPropertyType, &type, &format, &count, &after, &data) == Success && data != nullptr)
	{
		takes = type == XA_ATOM && format == 32 && count == 1;
		XFree(data);
	}

	if (!takes)
	{
		printf("x11_drop_send: window %lu does not say it takes files\n", windowNumber);
		return 3;
	}

	Window const source = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 10, 10, 0, 0, 0);

	XSetSelectionOwner(display, selection, source, CurrentTime);
	XSync(display, False);
	Send(target, enter, (long)source, ((long)version << 24), (long)(offerText ? textPlain : uriList), 0, 0);
	Send(target, position, (long)source, 0, (20L << 16) | 20L, 0, (long)actionCopy);
	WaitFor(&answeredPosition, 3.0);
	Send(target, drop, (long)source, 0, 0, 0, 0);
	WaitFor(&finishedTook, stayQuiet ? 9.0 : 5.0);
	printf("x11_drop_send: window %lu: the position was %s; the list was asked for %d time(s); the drop was %s\n", windowNumber,
		answeredPosition == 1 ? "accepted" : (answeredPosition == 0 ? "refused" : "not answered"), requests,
		finishedTook == 1 ? "taken" : (finishedTook == 0 ? "not taken" : "never finished"));
	XDestroyWindow(display, source);
	XCloseDisplay(display);
	return finishedTook == -1 ? 4 : 0;
}
