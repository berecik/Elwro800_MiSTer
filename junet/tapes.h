// List of the tapes (TAP, TZX) and snapshots (SNA, Z80) on the card, searched by SPEC.COM from CP/J.
#pragma once
#include "disk.h"
#include <atomic>
#include <thread>
struct Tape {
	Bytes data;
	bool tzx = false, snapshot = false;
}; // snapshot: 27 bytes of registers and 48 KB of memory
class TapeIndex {
	static constexpr size_t MAX_SIZE = 0x40000, PAGE_SIZE = 16;
	struct Item {
		fs::path path;
		std::string key, name;
	};
	std::vector<Item> items, results;
	size_t page = 0;
	std::vector<fs::path> smallDirs;
	std::atomic<bool> ready{ true };
	std::thread worker;
	std::atomic<bool> stop{ false };

	static std::string key(const std::string &s) {
		std::string o;
		for (unsigned char c : s)
			if (c < 128 && isalnum(c)) o += (char)toupper(c);
		return o;
	}
	static std::string ascii(const std::string &s, size_t n) {
		std::string o;
		for (unsigned char c : s) {
			if ((c & 0xC0) == 0x80) continue;
			o += c < 32 || c > 126 ? '_' : (char)c;
		}
		if (o.size() > n) o = o.substr(0, n - 1) + "~";
		return o;
	}
	void scan(const fs::path &k, std::vector<Item> &out, bool recursive) {
		std::error_code e;
		auto options = fs::directory_options::skip_permission_denied;
		auto add = [&](const fs::directory_entry &d) {
			auto n = d.path().filename().string();
			std::string r = d.path().extension().string();
			for (auto &c : r) c = (char)tolower((unsigned char)c);
			std::error_code e2;
			if (n[0] != '.' && (r == ".tap" || r == ".tzx" || r == ".sna" || r == ".z80") && d.is_regular_file(e2)) {
				auto s = d.path().stem().string();
				out.push_back({ d.path(), key(s), s });
			}
		};
		if (!recursive) {
			for (fs::directory_iterator i(k, options, e), z; !e && i != z; i.increment(e)) add(*i);
			return;
		}
		for (fs::recursive_directory_iterator i(k, options, e), z; !e && i != z && !stop; i.increment(e)) add(*i);
	}
	// a TZX with standard blocks (and descriptions) only is converted to TAP: it loads fast
	static bool toTap(const Bytes &t, Bytes &o) {
		size_t i = 10;
		auto w = [&](size_t k) { return k + 1 < t.size() ? t[k] | t[k + 1] << 8 : 1 << 20; };
		auto b = [&](size_t k) { return k < t.size() ? t[k] : 1 << 20; };
		o.clear();
		while (i < t.size()) {
			int id = t[i++];
			switch (id) {
			case 0x10: {
				size_t n = (size_t)w(i + 2);
				if (i + 4 + n > t.size() || n < 2) return false;
				o.push_back(n & 255);
				o.push_back(n >> 8 & 255);
				o.insert(o.end(), t.begin() + (long)i + 4, t.begin() + (long)(i + 4 + n));
				i += 4 + n;
			} break;
			case 0x20: i += 2; break;
			case 0x21: i += 1 + (size_t)b(i); break;
			case 0x22: break;
			case 0x30: i += 1 + (size_t)b(i); break;
			case 0x31: i += 2 + (size_t)b(i + 1); break;
			case 0x32: i += 2 + (size_t)w(i); break;
			case 0x33: i += 1 + 3 * (size_t)b(i); break;
			case 0x5A: i += 9; break;
			default: return false;
			}
		}
		return i == t.size() && !o.empty();
	}
	// 48K snapshot -> registers in T80 order (A F A' F' I R SP PC BC DE HL IX BC' DE' HL' IY, interrupt mode + IFF + border) and memory
	static bool fromSna(const Bytes &b, Bytes &o) {
		if (b.size() != 49179) return false;
		int sp = b[23] | b[24] << 8;
		if (sp < 0x4000 || sp > 0xFFFE) return false;
		int k = 27 + sp - 0x4000, n = (sp + 2) & 0xFFFF;
		int iff = b[19] >> 2 & 1;
		o = { b[22], b[21], b[8], b[7], b[0], b[20], (uint8_t)n, (uint8_t)(n >> 8), b[(size_t)k],
			b[(size_t)k + 1], b[13], b[14], b[11], b[12], b[9], b[10], b[17], b[18], b[5], b[6], b[3], b[4], b[1],
			b[2], b[15], b[16], (uint8_t)((b[25] & 3) | iff << 2 | iff << 3 | (b[26] & 7) << 4) };
		o.insert(o.end(), b.begin() + 27, b.end());
		return true;
	}
	static std::string fromZ80(const Bytes &b, Bytes &o) {
		const std::string damaged = "Uszkodzona migawka Z80.\r\n";
		if (b.size() < 32) return damaged;
		int pc = b[6] | b[7] << 8;
		uint8_t f = b[12] == 255 ? 1 : b[12];
		Bytes m(49152, 0);
		size_t i = 30;
		auto unpack = [&](size_t from, size_t to, size_t target, size_t n, bool packed) {
			size_t k = 0;
			while (k < n) {
				if (packed && from + 3 < to && b[from] == 0xED && b[from + 1] == 0xED) {
					for (int j = b[from + 2]; j > 0 && k < n; j--) m[target + k++] = b[from + 3];
					from += 4;
				} else if (from < to)
					m[target + k++] = b[from++];
				else
					return false;
			}
			return true;
		};
		if (pc) {
			if (!unpack(i, b.size(), 0, 49152, f & 0x20)) return damaged;
		} else {
			size_t extra = b[30] | b[31] << 8;
			if (b.size() < 35 || (extra != 23 && extra != 54 && extra != 55)) return damaged;
			int hw = b[34];
			pc = b[32] | b[33] << 8;
			if (!(hw <= 1 || (extra != 23 && hw == 3) || hw == 14)) return "To migawka z ZX Spectrum 128, tu nie zadziala.\r\n";
			i = 32 + extra;
			int seen = 0;
			while (i + 3 <= b.size()) {
				size_t n = b[i] | b[i + 1] << 8;
				int s = b[i + 2];
				i += 3;
				bool packed = n != 0xFFFF;
				if (!packed) n = 16384;
				if (i + n > b.size()) return damaged;
				int c = s == 8 ? 0 : s == 4 ? 1 : s == 5 ? 2 : -1;
				if (c >= 0) {
					if (!unpack(i, i + n, (size_t)c * 16384, 16384, packed)) return damaged;
					seen |= 1 << c;
				}
				i += n;
			}
			if (seen != 7) return damaged;
		}
		o = { b[0], b[1], b[21], b[22], b[10], (uint8_t)((b[11] & 127) | (f & 1) << 7), b[8], b[9], (uint8_t)pc,
			(uint8_t)(pc >> 8), b[2], b[3], b[13], b[14], b[4], b[5], b[25], b[26], b[15], b[16], b[17], b[18],
			b[19], b[20], b[23], b[24],
			(uint8_t)((b[29] & 3) | (b[27] ? 4 : 0) | (b[28] ? 8 : 0) | (f >> 1 & 7) << 4) };
		o.insert(o.end(), m.begin(), m.end());
		return "";
	}
	static std::string extension(const fs::path &p) {
		std::string r = p.extension().string();
		for (auto &c : r) c = (char)toupper((unsigned char)c);
		return r;
	}
	static std::string folderOf(const Item &p) { return ascii(p.path.parent_path().filename().string(), 16); }
	static std::string loadItem(const Item &p, Tape &t) {
		std::error_code e;
		auto n = fs::file_size(p.path, e);
		if (e || !n) return "Nie moge odczytac: " + ascii(p.name, 40) + "\r\n";
		if (n > MAX_SIZE) return "Tasma jest za duza (limit 256 KB): " + ascii(p.name, 40) + "\r\n";
		Bytes b = loadFile(p.path, MAX_SIZE);
		if (b.size() != n) return "Blad odczytu z karty.\r\n";
		auto r = extension(p.path);
		if (r == ".SNA" || r == ".Z80") {
			Bytes m;
			std::string error = r == ".Z80" ? fromZ80(b, m) : fromSna(b, m) ? "" : "To nie jest migawka SNA 48K.\r\n";
			if (!error.empty()) return error;
			t.data = m;
			t.snapshot = true;
			return "Uruchamiam: " + ascii(p.name, 50) + "\r\n";
		}
		t.tzx = b.size() > 10 && !memcmp(b.data(), "ZXTape!\x1a", 8);
		Bytes o;
		if (t.tzx && toTap(b, o)) {
			b = o;
			t.tzx = false;
		}
		t.data = b;
		return "Wczytuje: " + ascii(p.name, 50) + "\r\n";
	}
	std::string showPage() const {
		std::string o;
		size_t from = page * PAGE_SIZE;
		char s[100];
		for (size_t i = from; i < results.size() && i < from + PAGE_SIZE; i++) {
			snprintf(s, sizeof s, "%4zu %s%s (%s)\r\n", i + 1, ascii(results[i].name, 32).c_str(),
			         extension(results[i].path) == ".SNA" || extension(results[i].path) == ".Z80" ? " *" : "",
			         folderOf(results[i]).c_str());
			o += s;
		}
		snprintf(s, sizeof s, "Razem %zu. SPEC numer = start", results.size());
		o += s;
		if (from + PAGE_SIZE < results.size()) o += ", SPEC + = dalej";
		return o + "\r\n";
	}

public:
	static std::string loadPath(const fs::path &p, Tape &t) { return loadItem({ p, "", p.stem().string() }, t); }
	~TapeIndex() {
		stop = true;
		if (worker.joinable()) worker.join();
	}
	// bigDirs: scanned once, in the background, with subfolders; smallDirs: every time
	void start(std::vector<fs::path> bigDirs, std::vector<fs::path> m) {
		smallDirs = std::move(m);
		ready = false;
		worker = std::thread([this, bigDirs] {
			for (auto &k : bigDirs) scan(k, items, true);
			ready = true;
		});
	}
	void wait() {
		if (worker.joinable()) worker.join();
	}
	std::string search(const std::string &query, Tape &t) {
		std::vector<std::string> words;
		std::string q;
		for (char c : query + " ")
			if (c == ' ') {
				auto k = key(q);
				if (!k.empty()) words.push_back(k);
				q.clear();
			} else
				q += c;
		bool plus = query.find_first_not_of(' ') != std::string::npos && query[query.find_first_not_of(' ')] == '+';
		if (plus) {
			if ((page + 1) * PAGE_SIZE >= results.size()) return "To juz koniec listy.\r\n";
			page++;
			return showPage();
		}
		if (words.empty())
			return "SPEC nazwa  szuka tasmy (wystarczy czesc nazwy) i ja uruchamia\r\nSPEC numer  uruchamia pozycje z ostatniej "
			       "listy\r\nSPEC +      nastepna strona listy\r\n" +
			       (ready ? "Tasm w spisie: " + std::to_string(items.size()) + "\r\n"
			              : std::string("Spis tasm jeszcze powstaje.\r\n"));
		if (words.size() == 1 && words[0].size() < 6 && words[0].find_first_not_of("0123456789") == std::string::npos) {
			size_t n = (size_t)atoi(words[0].c_str());
			if (n >= 1 && n <= results.size()) return loadItem(results[n - 1], t);
		}
		std::vector<Item> W, D;
		std::string whole;
		for (auto &s : words) whole += s;
		for (auto &k : smallDirs) scan(k, D, false);
		auto matches = [&](const Item &p) {
			for (auto &s : words)
				if (p.key.find(s) == std::string::npos) return false;
			return true;
		};
		for (auto &p : D)
			if (matches(p)) W.push_back(p);
		if (ready)
			for (auto &p : items)
				if (matches(p)) W.push_back(p);
		if (W.empty()) return ready ? "Nie ma takiej tasmy.\r\n" : "Spis tasm jeszcze powstaje, sprobuj za chwile.\r\n";
		// exact name first, then the shorter ones; the same file (name and length) only once
		std::stable_sort(W.begin(), W.end(), [&](const Item &a, const Item &b) {
			bool x = a.key == whole, y = b.key == whole;
			if (x != y) return x;
			x = a.key.rfind(whole, 0) == 0;
			y = b.key.rfind(whole, 0) == 0;
			if (x != y) return x;
			return a.key < b.key;
		});
		if (W.size() <= 400) {
			std::set<std::pair<std::string, uintmax_t>> seen;
			std::vector<Item> U;
			for (auto &p : W) {
				std::error_code e;
				if (seen.insert({ p.key, fs::file_size(p.path, e) }).second) U.push_back(p);
			}
			W.swap(U);
		}
		results.swap(W);
		page = 0;
		if (results.size() == 1) return loadItem(results[0], t);
		return showPage();
	}
};
