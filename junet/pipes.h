// The byte channels which share the UART with JUNET (rtl/pipe.sv): the FujiNet pipe, relayed over TCP to a FujiNet program built for RS232,
// and the terminal: a telnet server for the CP/J console, open only while TERM.COM is active.
#pragma once
#include "screen.h"
#include <arpa/inet.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <functional>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

// CP/J console codes (a subset of VT52) to UTF-8 with ANSI codes. ESC [ passes through, for programs set up for an ANSI terminal.
class ToAnsi {
	enum { TEXT, ESC, ROW, COLUMN, ANSI } state = TEXT;
	int row = 0;

public:
	bool clears = false; // the last character cleared the screen
	std::string put(uint8_t c) {
		static const char *const HIGH[64] = { "╲", "Ą", "┐", "Ć", "┌", "Ę", "┘", "└", "─", "─", "│", "│", "Ł", "╱", "Ń", "Ó", //
			"╮", "╭", "╯", "Ś", "╰", "", "", "", "", "Ż", "Ź", "", "", "", "", "", //
			"", "ą", "", "ć", "", "ę", "", "", "", "", "", "", "ł", "", "ń", "ó", //
			"", "", "", "ś", "", "", "", "", "", "ż", "ź", "", "", "", "", "" };
		clears = false;
		switch (state) {
		case ROW:
			row = c - 32;
			state = COLUMN;
			return "";
		case COLUMN: {
			state = TEXT;
			char t[24];
			snprintf(t, sizeof t, "\033[%d;%dH", (row & 63) + 1, (uint8_t)(c - 32) + 1);
			return t;
		}
		case ANSI:
			if (c >= 0x40 && c < 0x7F) state = TEXT;
			return std::string(1, (char)c);
		case ESC:
			state = TEXT;
			switch (c) {
			case 'Y': state = ROW; return "";
			case '[': state = ANSI; return "\033[";
			case 'E': case 'J': clears = true; return "\033[J"; // CP/J: from the cursor to the end of the screen
			case 'K': return "\033[K";
			case 'H': return "\033[H";
			case 'L': return "\033[L";
			case 'M': return "\033[M";
			case 'A': return "\033[A";
			case 'B': return "\033[B";
			case 'C': return "\033[C";
			case 'D': return "\033[D";
			case 'I': return "\033M";
			case 'p': return "\033[7m";
			case 'q': return "\033[27m";
			case 'e': return "\033[?25h";
			case 'f': return "\033[?25l";
			}
			return "";
		case TEXT: break;
		}
		if (c == 0x1B) {
			state = ESC;
			return "";
		}
		if (c >= 0xC0) return HIGH[c & 63];
		if (c >= 0x80 || c == 0x0E || c == 0x14 || c == 0) return ""; // wide letters have no equivalent
		return std::string(1, (char)c);
	}
	void reset() { state = TEXT; }
};

// Keys of a telnet client or a plain connection to the codes of the Elwro keyboard.
class FromTelnet {
	int iac = 0; // 1 after IAC, 2 option, 3 subnegotiation, 4 IAC in it
	bool cr = false;
	std::string esc, utf;

public:
	void reset() {
		iac = 0;
		cr = false;
		esc.clear();
		utf.clear();
	}
	std::string flush() { // a lonely ESC: called when nothing follows it
		std::string o = esc;
		esc.clear();
		return o;
	}
	std::string put(uint8_t c) {
		if (iac) {
			switch (iac) {
			case 1: iac = c == 250 ? 3 : c >= 251 && c <= 254 ? 2 : 0; if (c != 255) return ""; break;
			case 2: iac = 0; return "";
			case 3: if (c == 255) iac = 4; return "";
			default: iac = c == 240 ? 0 : 3; return "";
			}
		} else if (c == 255) {
			iac = 1;
			return "";
		}
		if (cr) { // telnet sends CR LF or CR NUL
			cr = false;
			if (c == '\n' || c == 0) return "";
		}
		if (!esc.empty()) {
			esc += (char)c;
			if (esc.size() == 2 && (c == '[' || c == 'O')) return "";
			if (esc.size() == 2) return flush();
			if (c < 0x40 && esc.size() < 8) return "";
			static const struct { const char *seq; char key; } KEYS[] = { { "A", 5 }, { "B", 0x18 }, { "C", 4 }, { "D", 0x13 }, // WordStar keys, as on the Elwro keyboard
				{ "1;5C", 6 }, { "1;5D", 1 }, { "5~", 0x12 }, { "6~", 3 }, { "3~", 7 } };
			std::string o;
			for (auto &k : KEYS)
				if (esc.substr(2) == k.seq) o = k.key;
			esc.clear();
			return o;
		}
		if (c == 0x1B) {
			esc = "\033";
			return "";
		}
		if (c >= 0x80) {
			utf += (char)c;
			if (utf.size() < 2) return "";
			static const struct { const char *utf; uint8_t code; } PL[] = { { "ą", 0xE1 }, { "ć", 0xE3 }, { "ę", 0xE5 }, { "ł", 0xEC }, { "ń", 0xEE }, { "ó", 0xEF }, { "ś", 0xF3 }, { "ż", 0xF9 }, { "ź", 0xFA },
				{ "Ą", 0xC1 }, { "Ć", 0xC3 }, { "Ę", 0xC5 }, { "Ł", 0xCC }, { "Ń", 0xCE }, { "Ó", 0xCF }, { "Ś", 0xD3 }, { "Ż", 0xD9 }, { "Ź", 0xDA } };
			std::string o;
			for (auto &p : PL)
				if (utf == p.utf) o = (char)p.code;
			utf.clear();
			return o;
		}
		utf.clear();
		if (c == '\r') cr = true;
		if (c == 0x7F) c = 8;
		return std::string(1, (char)c);
	}
};

class Pipes {
	using Bytes = std::vector<uint8_t>;
	bool esc = false, terminalOn = false;
	int channel = 0, fuji = -1, server = -1, client = -1;
	int pipeCredit = 0, keyCredit = 0; // bytes sent to the core and not read by the computer yet
	bool connecting = false;
	Bytes toFuji;
	std::string keys, screen, out;
	ToAnsi ansi;
	FromTelnet telnet, keyboard;
	Screen local; // the terminal shown by the core
	bool localDirty = false;
	int keyHigh = 0;
	int64_t localAt = 0;
	static constexpr int PIPE_MAX = 1536, KEYS_MAX = 128;

	void sendOn(int ch, const uint8_t *b, size_t n) {
		Bytes o = { 0x7D, (uint8_t)(0x10 + ch) };
		for (size_t i = 0; i < n; i++) {
			o.push_back(b[i]);
			if (b[i] == 0x7D) o.push_back(0x5D);
		}
		o.push_back(0x7D);
		o.push_back(0x10);
		send(o);
	}
	static void shut(int &s) {
		if (s >= 0) close(s);
		s = -1;
	}
	void openFuji() {
		if (fuji >= 0 || !fujiPort) return;
		fuji = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
		sockaddr_in a{};
		a.sin_family = AF_INET;
		a.sin_port = htons((uint16_t)fujiPort);
		a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		int one = 1;
		setsockopt(fuji, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
		connecting = connect(fuji, (sockaddr *)&a, sizeof a) != 0;
		if (connecting && errno != EINPROGRESS) shut(fuji);
	}
	void closeFuji() {
		shut(fuji);
		toFuji.clear();
	}
	void openTerminal() {
		terminalOn = true;
		screen.clear();
		out.clear();
		keys.clear();
		keyCredit = 0;
		ansi.reset();
		local.reset();
		local.info = "telnet " + address() + " " + std::to_string(termPort);
		localDirty = true;
		keyboard.reset();
		std::string t = "Terminal: telnet " + address() + " " + std::to_string(termPort) + "\r\n";
		if (server < 0 && termPort) {
			server = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
			int one = 1;
			setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
			sockaddr_in a{};
			a.sin_family = AF_INET;
			a.sin_port = htons((uint16_t)termPort);
			if (bind(server, (sockaddr *)&a, sizeof a) || listen(server, 1)) {
				shut(server);
				t = "Blad: port " + std::to_string(termPort) + " jest zajety\r\n";
			}
		}
		if (client >= 0) t = "Terminal polaczony\r\n";
		t += '\0'; // TERM.COM shows this text on the Elwro screen
		keyCredit += (int)t.size();
		sendOn(2, (const uint8_t *)t.data(), t.size());
	}
	void closeTerminal() {
		terminalOn = false;
		if (client >= 0) {
			out += "\r\n[Elwro: koniec pracy terminala]\r\n";
			flushOut();
		}
		shut(client);
		shut(server);
	}
	void flushOut() {
		if (client < 0 || out.empty()) return;
		ssize_t n = ::send(client, out.data(), out.size(), MSG_NOSIGNAL | MSG_DONTWAIT);
		if (n > 0) out.erase(0, (size_t)n);
		else if (n < 0 && errno != EAGAIN && errno != EINTR) shut(client);
		if (out.size() > 65536) out.clear(); // a client that does not read
	}
	void command(uint8_t c) {
		if (c >= 0x80 && c < 0xA0) keyHigh = c & 31;
		if (c >= 0xA0 && c < 0xC0) typed(local.key((keyHigh & 15) << 5 | (c & 31), keyHigh & 16));
		switch (c) {
		case 0x10: case 0x11: case 0x12: channel = c & 3; break;
		case 0x13: // reset of the computer
			channel = 0;
			pipeCredit = keyCredit = 0;
			closeFuji();
			if (terminalOn) closeTerminal();
			break;
		case 0x14: // the pipe was flushed
			pipeCredit = 0;
			toFuji.clear();
			drainFuji();
			openFuji();
			break;
		case 0x15: openTerminal(); break;
		case 0x16: closeTerminal(); break;
		case 0x17: if (keyCredit) keyCredit--; break;
		case 0x18: pipeCredit = std::max(0, pipeCredit - 128); break;
		}
	}
	void typed(const std::string &s) { // keys of the terminal shown by the core
		localDirty = true;
		if (keys.size() > 1024) return;
		for (char c : s) keys += keyboard.put((uint8_t)c);
		keys += keyboard.flush();
	}
	void showLocal() {
		int64_t now = Screen::now();
		if (now - localAt > 5000) localDirty = true; // the clock
		if (!localDirty || now - localAt < 15) return;
		localAt = now;
		Bytes b;
		localDirty = !local.render(b, 300); // 15 ms of the UART
		if (!b.empty()) sendOn(3, b.data(), b.size());
	}
	void drainFuji() {
		uint8_t b[512];
		while (fuji >= 0 && !connecting && recv(fuji, b, sizeof b, MSG_DONTWAIT) > 0) {}
	}

public:
	std::function<void(const std::vector<uint8_t> &)> send; // to the core
	std::function<void(uint8_t)> junet;                     // bytes that belong to JUNET, with their 7D codes
	int fujiPort = 0, termPort = 0;                         // 0 = off

	static std::string address() { // the first address in the local network
		std::string o = "?";
		ifaddrs *l = nullptr;
		if (getifaddrs(&l)) return o;
		for (auto *i = l; i; i = i->ifa_next)
			if (o == "?" && i->ifa_addr && i->ifa_addr->sa_family == AF_INET && !(i->ifa_flags & IFF_LOOPBACK) && (i->ifa_flags & IFF_UP)) {
				char t[INET_ADDRSTRLEN];
				if (inet_ntop(AF_INET, &((sockaddr_in *)i->ifa_addr)->sin_addr, t, sizeof t)) o = t;
			}
		freeifaddrs(l);
		return o;
	}
	void receive(uint8_t c) { // from the core
		if (!esc && c == 0x7D) {
			esc = true;
			return;
		}
		if (esc) {
			esc = false;
			if ((c >= 0x10 && c <= 0x18) || (c >= 0x80 && c < 0xC0)) return command(c);
			if (c != 0x5D) { // JUNET: start of a frame
				channel = 0;
				junet(0x7D);
				junet(c);
				return;
			}
			c = 0x7D;
			if (channel == 0) {
				junet(0x7D);
				junet(0x5D);
				return;
			}
		}
		if (channel == 0) junet(c);
		if (channel == 1) {
			openFuji();
			toFuji.push_back(c);
			if (toFuji.size() > 65536) toFuji.clear();
		}
		if (channel == 2 && terminalOn) {
			auto t = ansi.put(c);
			screen += t; // what a terminal that connects later should see
			if (screen.size() > 8192) screen.erase(0, screen.find('\n', 4096) + 1);
			if (client >= 0) out += t;
			local.feed(t);
			localDirty = true;
		}
	}
	int timeout() const { return terminalOn ? (localDirty || local.keyHeld() ? 15 : 250) : 1000; } // for poll
	void addPolls(std::vector<pollfd> &p) const {
		if (fuji >= 0) p.push_back({ fuji, (short)((pipeCredit < PIPE_MAX && !connecting ? POLLIN : 0) | (!toFuji.empty() || connecting ? POLLOUT : 0)), 0 });
		if (server >= 0) p.push_back({ server, POLLIN, 0 });
		if (client >= 0) p.push_back({ client, (short)((keys.size() < 1024 ? POLLIN : 0) | (out.empty() ? 0 : POLLOUT)), 0 });
	}
	void step() { // after each poll
		if (fuji >= 0 && connecting) {
			pollfd p{ fuji, POLLOUT, 0 };
			if (::poll(&p, 1, 0) > 0) {
				int e = 0;
				socklen_t n = sizeof e;
				getsockopt(fuji, SOL_SOCKET, SO_ERROR, &e, &n);
				if (e) closeFuji();
				else connecting = false;
			}
		}
		if (fuji >= 0 && !connecting) {
			if (!toFuji.empty()) {
				ssize_t n = ::send(fuji, toFuji.data(), toFuji.size(), MSG_NOSIGNAL | MSG_DONTWAIT);
				if (n > 0) toFuji.erase(toFuji.begin(), toFuji.begin() + n);
			}
			uint8_t b[256];
			while (fuji >= 0 && pipeCredit < PIPE_MAX) {
				ssize_t n = recv(fuji, b, std::min<size_t>(sizeof b, (size_t)(PIPE_MAX - pipeCredit)), MSG_DONTWAIT);
				if (n > 0) {
					pipeCredit += (int)n;
					sendOn(1, b, (size_t)n);
				} else {
					if (n == 0 || (errno != EAGAIN && errno != EINTR)) closeFuji();
					break;
				}
			}
		}
		if (server >= 0) {
			int c = accept4(server, nullptr, nullptr, SOCK_NONBLOCK);
			if (c >= 0) {
				shut(client);
				client = c;
				telnet.reset();
				keys.clear();
				out = "\377\373\001\377\373\003\377\375\003"; // the server echoes, no line mode
				out += "\033[2J\033[H" + screen;
			}
		}
		if (client >= 0 && keys.size() < 1024) {
			uint8_t b[256];
			ssize_t n = recv(client, b, sizeof b, MSG_DONTWAIT);
			for (ssize_t i = 0; i < n; i++) keys += telnet.put(b[i]);
			if (n > 0) keys += telnet.flush(); // an escape sequence arrives in one piece, a lonely ESC is the key
			if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) shut(client);
		}
		if (terminalOn) {
			auto k = local.repeat();
			if (!k.empty()) typed(k);
			showLocal();
		}
		if (!keys.empty() && keyCredit < KEYS_MAX) {
			size_t n = std::min(keys.size(), (size_t)(KEYS_MAX - keyCredit));
			sendOn(2, (const uint8_t *)keys.data(), n);
			keyCredit += (int)n;
			keys.erase(0, n);
		}
		flushOut();
	}
	~Pipes() {
		shut(fuji);
		shut(client);
		shut(server);
	}
};
