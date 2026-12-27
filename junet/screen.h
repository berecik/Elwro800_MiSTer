// The terminal shown by the core (rtl/textscreen.sv): 80x25 characters and a status line. It keeps the screen in memory, understands UTF-8 text
// with ANSI/VT100 codes, and sends the core only what has changed. Also the PC keyboard: PS/2 codes to characters, key repeat, history.
#pragma once
#include "term_font.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <deque>
#include <string>
#include <vector>

class Screen {
public:
	static constexpr int COLS = 80, ROWS = 25, HISTORY = 2000;
	std::string info; // shown on the status line
	static inline int64_t (*now)() = [] { // milliseconds; the simulator puts its own clock here
		using namespace std::chrono;
		return (int64_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
	};

private:
	struct Cell {
		uint8_t glyph = ' ', attr = 0x07;
		bool operator==(const Cell &) const = default;
	};
	using Line = std::array<Cell, COLS>;
	struct Row {
		Line line{};
		int memory = 0; // its row in the memory of the core
	};
	std::array<Row, ROWS + 1> rows; // the last one is the status line
	std::deque<Line> history;
	int back = 0; // how many lines above the end are shown
	int x = 0, y = 0, savedX = 0, savedY = 0, top = 0, bottom = ROWS - 1;
	uint8_t color = 0x07;
	bool bold = false, inverse = false, cursorOn = true, wrapNext = false;
	// what the core shows now
	std::array<Line, 32> sentLines{};
	std::array<int, 32> sentMap{};
	std::array<int, 3> sentCursor{};
	int sentAttr = -1, sentOn = -1;
	bool visible = true, known = false;
	// parser
	enum { TEXT, ESC, CSI } state = TEXT;
	std::vector<int> par;
	bool priv = false;
	uint32_t uni = 0;
	int uniLeft = 0;
	// keyboard
	bool shift = false, ctrl = false, altgr = false, caps = false;
	int held = -1;
	std::string heldText;
	int64_t repeatAt = 0;

	uint8_t attr() const {
		uint8_t fg = color & 15, bg = color >> 4;
		if (bold) fg |= 8;
		return inverse ? (uint8_t)(fg << 4 | bg) : (uint8_t)(bg << 4 | fg);
	}
	Cell blank() const { return { ' ', (uint8_t)(inverse ? 0x07 : (color & 0xF0) | 7) }; }
	static uint8_t glyph(uint32_t c) {
		if (c >= 0x20 && c < 0x7F) return (uint8_t)c;
		auto e = std::end(TERM_FONT);
		auto i = std::lower_bound(std::begin(TERM_FONT), e, c, [](auto &f, uint32_t v) { return f.unicode < v; });
		return i != e && i->unicode == c ? i->glyph : (uint8_t)'?';
	}
	void scroll(int from, int to, int n) { // n > 0: up
		for (; n > 0; n--) {
			if (from == 0) {
				history.push_back(rows[0].line);
				if (history.size() > HISTORY) history.pop_front();
				else if (back) back = std::min(back + 1, (int)history.size());
			}
			std::rotate(rows.begin() + from, rows.begin() + from + 1, rows.begin() + to + 1);
			rows[to].line.fill(blank());
		}
		for (; n < 0; n++) {
			std::rotate(rows.begin() + from, rows.begin() + to, rows.begin() + to + 1);
			rows[from].line.fill(blank());
		}
	}
	void lineFeed() {
		if (y == bottom) scroll(top, bottom, 1);
		else if (y < ROWS - 1) y++;
	}
	void draw(uint32_t c) {
		if (wrapNext) {
			x = 0;
			lineFeed();
			wrapNext = false;
		}
		rows[y].line[x] = { glyph(c), attr() };
		if (x == COLS - 1) wrapNext = true;
		else x++;
	}
	void clear(int y0, int x0, int y1, int x1) { // up to and including the last cell
		for (int i = y0 * COLS + x0; i <= y1 * COLS + x1; i++) rows[i / COLS].line[i % COLS] = blank();
	}
	int p(size_t i, int normal = 1) const { return i < par.size() && par[i] > 0 ? par[i] : normal; }
	void csi(char c) {
		if (priv) {
			if (p(0) == 25 && (c == 'h' || c == 'l')) cursorOn = c == 'h';
			return;
		}
		int n = std::min(p(0), 1000);
		wrapNext = false;
		switch (c) {
		case 'A': y = std::max(0, y - n); break;
		case 'B': y = std::min(ROWS - 1, y + n); break;
		case 'C': x = std::min(COLS - 1, x + n); break;
		case 'D': x = std::max(0, x - n); break;
		case 'G': x = std::min(COLS, n) - 1; break;
		case 'd': y = std::min(ROWS, n) - 1; break;
		case 'H': case 'f':
			y = std::min(ROWS, n) - 1;
			x = std::min(COLS, p(1)) - 1;
			break;
		case 'J':
			if (p(0, 0) == 0) clear(y, x, ROWS - 1, COLS - 1);
			else if (p(0, 0) == 1) clear(0, 0, y, x);
			else clear(0, 0, ROWS - 1, COLS - 1);
			break;
		case 'K':
			clear(y, p(0, 0) ? 0 : x, y, p(0, 0) == 1 ? x : COLS - 1);
			break;
		case 'L': if (y >= top && y <= bottom) scrollInside(-std::min(n, bottom - y + 1)); break;
		case 'M': if (y >= top && y <= bottom) scrollInside(std::min(n, bottom - y + 1)); break;
		case 'S': scroll(top, bottom, std::min(n, ROWS)); break;
		case 'T': scroll(top, bottom, -std::min(n, ROWS)); break;
		case '@': {
			auto &l = rows[y].line;
			n = std::min(n, COLS - x);
			std::copy_backward(l.begin() + x, l.end() - n, l.end());
			std::fill(l.begin() + x, l.begin() + x + n, blank());
			break;
		}
		case 'P': {
			auto &l = rows[y].line;
			n = std::min(n, COLS - x);
			std::copy(l.begin() + x + n, l.end(), l.begin() + x);
			std::fill(l.end() - n, l.end(), blank());
			break;
		}
		case 'r':
			top = std::min(p(0), ROWS) - 1;
			bottom = std::min(p(1, ROWS), ROWS) - 1;
			if (top >= bottom) top = 0, bottom = ROWS - 1;
			x = y = 0;
			break;
		case 's': savedX = x, savedY = y; break;
		case 'u': x = savedX, y = savedY; break;
		case 'm':
			if (par.empty()) par = { 0 };
			for (int a : par) {
				if (a <= 0) color = 7, bold = inverse = false;
				else if (a == 1) bold = true;
				else if (a == 22) bold = false;
				else if (a == 7) inverse = true;
				else if (a == 27) inverse = false;
				else if (a >= 30 && a <= 37) color = (uint8_t)((color & 0xF0) | (a - 30));
				else if (a == 39) color = (uint8_t)((color & 0xF0) | 7);
				else if (a >= 40 && a <= 47) color = (uint8_t)((color & 15) | (a - 40) << 4);
				else if (a == 49) color &= 15;
				else if (a >= 90 && a <= 97) color = (uint8_t)((color & 0xF0) | (a - 82));
				else if (a >= 100 && a <= 107) color = (uint8_t)((color & 15) | (a - 92) << 4);
			}
			break;
		}
	}
	void scrollInside(int n) { // insert or delete lines at the cursor: not a part of the history
		for (; n > 0; n--) {
			std::rotate(rows.begin() + y, rows.begin() + y + 1, rows.begin() + bottom + 1);
			rows[bottom].line.fill(blank());
		}
		if (n < 0) scroll(y, bottom, n);
		x = 0;
	}
	void put(uint8_t c) {
		if (state == ESC) {
			state = TEXT;
			if (c == '[') {
				state = CSI;
				par.clear();
				priv = false;
			} else if (c == 'M') {
				if (y == top) scroll(top, bottom, -1);
				else if (y) y--;
			} else if (c == '7') savedX = x, savedY = y;
			else if (c == '8') x = savedX, y = savedY;
			return;
		}
		if (state == CSI) {
			if (c == '?') priv = true;
			else if (c >= '0' && c <= '9') {
				if (par.empty()) par.push_back(0);
				par.back() = std::min(par.back() * 10 + (c - '0'), 9999);
			} else if (c == ';') {
				if (par.empty()) par.push_back(0);
				if (par.size() < 16) par.push_back(0);
			} else if (c >= 0x40) {
				state = TEXT;
				csi((char)c);
			}
			return;
		}
		if (c >= 0x80) { // UTF-8
			if (c >= 0xC0) {
				uniLeft = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
				uni = c & (0x3F >> uniLeft);
			} else if (uniLeft) {
				uni = uni << 6 | (c & 0x3F);
				if (--uniLeft == 0) draw(uni);
			}
			return;
		}
		uniLeft = 0;
		switch (c) {
		case 0x1B: state = ESC; break;
		case '\r': x = 0; wrapNext = false; break;
		case '\n': case 11: lineFeed(); wrapNext = false; break;
		case 8: if (x) x--; wrapNext = false; break;
		case 9: x = std::min(COLS - 1, (x | 7) + 1); break;
		default: if (c >= 0x20 && c != 0x7F) draw(c);
		}
	}
	void statusLine() {
		std::time_t t = std::time(nullptr);
		char clock[8];
		std::strftime(clock, sizeof clock, "%H:%M", std::localtime(&t));
		std::string s = back ? " HISTORIA: " + std::to_string(back) + " wierszy wyżej    Shift+PgDn = niżej, inny klawisz = koniec" : " CP/J   " + info + "  F11 = Elwro  Shift+PgUp = historia";
		Line l;
		l.fill({ ' ', (uint8_t)(back ? 0x30 : 0x4F) });
		int k = 0;
		uint32_t u = 0;
		int left = 0;
		for (uint8_t c : s) {
			if (c >= 0xC0) u = c & 0x1F, left = 1;
			else if (c >= 0x80 && left) u = u << 6 | (c & 0x3F), left = 0;
			else u = c;
			if (!left && k < COLS - 7) l[k++].glyph = glyph(u);
		}
		for (int i = 0; clock[i]; i++) l[COLS - 6 + i].glyph = (uint8_t)clock[i];
		rows[ROWS].line = l;
	}

public:
	Screen() { reset(); }
	void reset() {
		for (int i = 0; i <= ROWS; i++) {
			rows[i].memory = i;
			rows[i].line.fill({});
		}
		history.clear();
		back = x = y = savedX = savedY = top = 0;
		bottom = ROWS - 1;
		color = 7;
		bold = inverse = wrapNext = false;
		cursorOn = visible = true;
		state = TEXT;
		uniLeft = 0;
		shift = ctrl = altgr = false;
		held = -1;
		known = false; // the core has to get everything
	}
	void feed(const std::string &s) {
		for (char c : s) put((uint8_t)c);
	}
	// Adds the commands for the core to o, about limit bytes at most. Returns true when the core shows everything.
	bool render(std::vector<uint8_t> &o, size_t limit) {
		if (!known) {
			for (auto &l : sentLines) l.fill({ 0, 0 });
			sentMap.fill(-1);
			sentCursor = { -1, -1, -1 };
			sentAttr = sentOn = -1;
			known = true;
		}
		size_t start = o.size();
		auto add = [&](std::initializer_list<int> b) {
			for (int v : b) o.push_back((uint8_t)v);
		};
		statusLine();
		bool all = true;
		for (int r = 0; r <= ROWS && all; r++) {
			int m = rows[r].memory;
			const Line &want = r == ROWS ? rows[r].line : r < back ? history[history.size() - (size_t)back + (size_t)r] : rows[r - back].line;
			Line &have = sentLines[m];
			for (int c = 0; c < COLS;) {
				if (want[c] == have[c]) {
					c++;
					continue;
				}
				if (o.size() - start > limit) {
					all = false;
					break;
				}
				add({ 1, m, c });
				int same = 0;
				while (c < COLS && same < 4) { // a short unchanged piece is cheaper to send than a new position
					int n = 1;
					while (c + n < COLS && want[c + n] == want[c]) n++;
					if (want[c].attr != sentAttr) add({ 2, sentAttr = want[c].attr });
					same = want[c] == have[c] ? same + 1 : 0;
					if (n > 4) {
						add({ 4, n, want[c].glyph });
						same = 0;
					} else {
						n = 1;
						if (want[c].glyph < 0x20) add({ 3 });
						add({ want[c].glyph });
					}
					for (int i = 0; i < n; i++, c++) have[c] = want[c];
				}
			}
			if (all && sentMap[r] != m) add({ 5, r, sentMap[r] = m });
		}
		std::array<int, 3> cur = { y, x, cursorOn && !back ? 1 : 0 };
		if (all && cur != sentCursor) {
			add({ 6, cur[0], cur[1], cur[2] });
			sentCursor = cur;
		}
		if (all && sentOn != visible) add({ 7, sentOn = visible });
		return all;
	}
	// A key of the PS/2 keyboard (code with 100h = extended). Returns what a terminal would send.
	std::string key(int code, bool down) {
		switch (code) {
		case 0x12: case 0x59: shift = down; return "";
		case 0x14: case 0x114: ctrl = down; return "";
		case 0x111: altgr = down; return "";
		case 0x58: if (down) caps = !caps; return "";
		case 0x78: // F11
			if (down) visible = !visible;
			shift = ctrl = altgr = false;
			held = -1;
			return "";
		}
		if (!down) {
			if (code == held) held = -1;
			return "";
		}
		if (code == held) return ""; // our own repeat is used
		held = code;
		repeatAt = now() + 400;
		return heldText = text(code);
	}
	std::string repeat() { // called often: the key held down
		if (held < 0 || now() < repeatAt) return "";
		repeatAt = now() + 33;
		if (shift && (held == 0x17D || held == 0x17A)) return text(held);
		return heldText;
	}
	bool keyHeld() const { return held >= 0; }

private:
	std::string text(int code) {
		if (shift && (code == 0x17D || code == 0x17A)) { // Page Up, Page Down with Shift
			back = std::clamp(back + (code == 0x17D ? ROWS - 1 : 1 - ROWS), 0, std::min((int)history.size(), HISTORY));
			return "";
		}
		back = 0;
		static const struct { int code; const char *text, *withCtrl; } SPECIAL[] = { { 0x5A, "\r", "\r" }, { 0x15A, "\r", "\r" }, { 0x66, "\177", "\177" }, { 0x0D, "\t", "\t" }, { 0x76, "\033", "\033" },
			{ 0x175, "\033[A", "\x17" }, { 0x172, "\033[B", "\x1A" }, { 0x174, "\033[C", "\033[1;5C" }, { 0x16B, "\033[D", "\033[1;5D" }, { 0x17D, "\033[5~", "\x11\x12" }, { 0x17A, "\033[6~", "\x11\x03" },
			{ 0x171, "\033[3~", "\x14" }, { 0x170, "\x16", "\x16" }, { 0x16C, "\x11s", "\x11\x12" }, { 0x169, "\x11" "d", "\x11\x03" }, { 0x14A, "/", "/" } }; // WordStar codes
		for (auto &s : SPECIAL)
			if (s.code == code) return ctrl ? s.withCtrl : s.text;
		if (code >= 0x100) return "";
		static const struct { int code; char normal, shifted; } KEYS[] = { { 0x0E, '`', '~' }, { 0x16, '1', '!' }, { 0x1E, '2', '@' }, { 0x26, '3', '#' }, { 0x25, '4', '$' }, { 0x2E, '5', '%' }, { 0x36, '6', '^' },
			{ 0x3D, '7', '&' }, { 0x3E, '8', '*' }, { 0x46, '9', '(' }, { 0x45, '0', ')' }, { 0x4E, '-', '_' }, { 0x55, '=', '+' }, { 0x15, 'q', 'Q' }, { 0x1D, 'w', 'W' }, { 0x24, 'e', 'E' }, { 0x2D, 'r', 'R' },
			{ 0x2C, 't', 'T' }, { 0x35, 'y', 'Y' }, { 0x3C, 'u', 'U' }, { 0x43, 'i', 'I' }, { 0x44, 'o', 'O' }, { 0x4D, 'p', 'P' }, { 0x54, '[', '{' }, { 0x5B, ']', '}' }, { 0x5D, '\\', '|' }, { 0x61, '\\', '|' },
			{ 0x1C, 'a', 'A' }, { 0x1B, 's', 'S' }, { 0x23, 'd', 'D' }, { 0x2B, 'f', 'F' }, { 0x34, 'g', 'G' }, { 0x33, 'h', 'H' }, { 0x3B, 'j', 'J' }, { 0x42, 'k', 'K' }, { 0x4B, 'l', 'L' }, { 0x4C, ';', ':' },
			{ 0x52, '\'', '"' }, { 0x1A, 'z', 'Z' }, { 0x22, 'x', 'X' }, { 0x21, 'c', 'C' }, { 0x2A, 'v', 'V' }, { 0x32, 'b', 'B' }, { 0x31, 'n', 'N' }, { 0x3A, 'm', 'M' }, { 0x41, ',', '<' }, { 0x49, '.', '>' },
			{ 0x4A, '/', '?' }, { 0x29, ' ', ' ' }, { 0x70, '0', '0' }, { 0x69, '1', '1' }, { 0x72, '2', '2' }, { 0x7A, '3', '3' }, { 0x6B, '4', '4' }, { 0x73, '5', '5' }, { 0x74, '6', '6' }, { 0x6C, '7', '7' },
			{ 0x75, '8', '8' }, { 0x7D, '9', '9' }, { 0x71, '.', '.' }, { 0x79, '+', '+' }, { 0x7B, '-', '-' }, { 0x7C, '*', '*' } };
		for (auto &k : KEYS) {
			if (k.code != code) continue;
			bool letter = k.normal >= 'a' && k.normal <= 'z', upper = shift != (letter && caps);
			char c = upper ? k.shifted : k.normal;
			if (altgr) {
				static const char *const FROM = "acelnoszx", *const SMALL[] = { "ą", "ć", "ę", "ł", "ń", "ó", "ś", "ż", "ź" }, *const BIG[] = { "Ą", "Ć", "Ę", "Ł", "Ń", "Ó", "Ś", "Ż", "Ź" };
				for (int i = 0; FROM[i]; i++)
					if (FROM[i] == k.normal) return upper ? BIG[i] : SMALL[i];
				return "";
			}
			if (ctrl) {
				if (letter || k.normal == '[' || k.normal == '\\' || k.normal == ']') return std::string(1, (char)(k.normal & 0x1F));
				if (code == 0x36) return "\x1E"; // Ctrl+^
				if (code == 0x4E) return "\x1F"; // Ctrl+_
				return "";
			}
			return std::string(1, c);
		}
		return "";
	}
};
