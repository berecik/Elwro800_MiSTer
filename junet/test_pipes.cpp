// Test of pipes.h on a PC: channels, terminal translation, flow control. g++ -std=c++20 -fsanitize=address,undefined junet/test_pipes.cpp
#include "pipes.h"
#include <cassert>
#include <iostream>
using Bytes = std::vector<uint8_t>;
static Bytes toCore, junet;
static int failed = 0;
static void check(const char *name, bool ok) {
	std::cout << (ok ? "ok   " : "FAIL ") << name << "\n";
	failed += !ok;
}
static int dial(int port) {
	int s = socket(AF_INET, SOCK_STREAM, 0);
	sockaddr_in a{};
	a.sin_family = AF_INET;
	a.sin_port = htons((uint16_t)port);
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	return connect(s, (sockaddr *)&a, sizeof a) ? -1 : s;
}
static std::string get(int s) {
	char b[8192];
	usleep(20000);
	ssize_t n = recv(s, b, sizeof b, MSG_DONTWAIT);
	return n > 0 ? std::string(b, (size_t)n) : "";
}
static Bytes channel(int ch) { // the bytes sent to the core on one channel, without codes
	Bytes o;
	int c = 0;
	for (size_t i = 0; i < toCore.size(); i++) {
		uint8_t b = toCore[i];
		if (b == 0x7D) {
			b = toCore[++i];
			if (b != 0x5D) {
				c = b & 3;
				continue;
			}
			b = 0x7D;
		}
		if (c == ch) o.push_back(b);
	}
	return o;
}
int main() {
	Pipes p;
	p.termPort = 23231;
	p.fujiPort = 23232;
	p.send = [](const Bytes &b) { toCore.insert(toCore.end(), b.begin(), b.end()); };
	p.junet = [](uint8_t c) { junet.push_back(c); };
	auto core = [&](const std::string &s) {
		for (char c : s) p.receive((uint8_t)c);
	};
	auto steps = [&] {
		for (int i = 0; i < 5; i++) {
			p.step();
			usleep(3000);
		}
	};
	using namespace std::string_literals;
	core("\x7D\x01\x00\x02\x7D\x5D"s);
	check("JUNET bytes pass unchanged", junet == Bytes({ 0x7D, 1, 0, 2, 0x7D, 0x5D }));
	check("no terminal before TERM", dial(23231) < 0);
	core("\x7D\x15"s);
	auto t = channel(2);
	check("TERM gets the address and 0", t.size() > 20 && t.back() == 0);
	core("\x7D\x12Witaj \xE1\xEC\r\n"s);
	int s = dial(23231);
	steps();
	auto o = get(s);
	check("a late terminal sees the screen, Polish letters", o.find("Witaj ął\r\n") != std::string::npos);
	core("\x1BY\x25\x2A" "x\x1B" "E\x7D\x5D"s);
	steps();
	o = get(s);
	check("cursor, clear, byte 7D", o == "\033[6;11Hx\033[J}");
	toCore.clear();
	std::string k = "dir\r\n\033[A\177ż\377\375\001z";
	send(s, k.data(), k.size(), 0);
	steps();
	check("keys: CR LF, arrow, backspace, Polish letter, telnet command", channel(2) == Bytes({ 'd', 'i', 'r', 13, 5, 8, 0xF9, 'z' }));
	toCore.clear();
	k = std::string(300, 'a');
	send(s, k.data(), k.size(), 0);
	steps();
	size_t first = channel(2).size();
	for (int i = 0; i < 100; i++) core("\x7D\x17"s);
	steps();
	check("no more than 128 unread keys", first <= 128 && channel(2).size() == first + 100);
	core("\x7D\x16"s);
	check("the terminal ends with TERM 0", dial(23231) < 0);
	// keys of the core's own terminal: Enter (5A) pressed, held, released
	static int64_t clock = 0;
	Screen::now = [] { return clock; };
	core("\x7D\x15\x7D\x92\x7D\xBA"s);
	toCore.clear();
	clock = 390;
	p.step();
	size_t before = channel(2).size();
	clock = 440;
	p.step();
	clock = 480;
	p.step();
	size_t held = channel(2).size();
	core("\x7D\x82\x7D\xBA"s);
	clock = 2000;
	p.step();
	check("key repeat starts after 0.4 s and stops", before == 1 && held == 3 && channel(2).size() == 3);
	core("\x7D\x16"s);
	// FujiNet
	int l = socket(AF_INET, SOCK_STREAM, 0), one = 1;
	setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
	sockaddr_in a{};
	a.sin_family = AF_INET;
	a.sin_port = htons(23232);
	assert(!bind(l, (sockaddr *)&a, sizeof a) && !listen(l, 1));
	core("\x7D\x14\x7D\x11\xC0\x70\x7D\x5D\xC0"s);
	steps();
	int f = accept(l, nullptr, nullptr);
	steps();
	check("FujiNet gets the bytes", get(f) == "\xC0\x70\x7D\xC0");
	toCore.clear();
	k = std::string(4000, '\x7D');
	send(f, k.data(), k.size(), 0);
	steps();
	first = channel(1).size();
	for (int i = 0; i < 8; i++) core("\x7D\x18"s);
	steps();
	check("no more than 1536 unread bytes", first == 1536 && channel(1).size() == 1536 + 1024);
	core("\x7D\x13"s);
	steps();
	char b;
	while (recv(f, &b, 1, MSG_DONTWAIT) > 0) {}
	check("reset closes the connection", recv(f, &b, 1, MSG_DONTWAIT) == 0);
	std::cout << (failed ? "FAILED\n" : "all passed\n");
	return failed != 0;
}
