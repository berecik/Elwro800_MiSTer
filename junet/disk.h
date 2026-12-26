// A folder of the SD card presented as a CP/J disk (720 KB: 2 KB blocks, 256 entries, 2 system tracks).
// Writing (when enabled): sectors wait in memory; commit() turns them into files after CLOSE, ERA and REN.
// No version is ever lost: a changed or deleted file is first moved to .kopie/.
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

inline Bytes loadFile(const fs::path &p, size_t maxSize = 1 << 20) {
	std::ifstream f(p, std::ios::binary);
	Bytes b;
	if (f) {
		b.resize(maxSize);
		f.read((char *)b.data(), maxSize);
		b.resize(f.gcount());
	}
	return b;
}

class Disk {
	static constexpr int BLOCK = 2048, BLOCKS = 355, ENTRIES = 256, DIR_BLOCKS = 4, SECTORS = 9, SYS_TRACKS = 2;
	struct File {
		fs::path path;
		uintmax_t length = 0;
		fs::file_time_type mtime;
		std::vector<int> blocks;
		bool placed = false;
	};
	fs::path root;
	std::map<std::string, File> files;
	Bytes directory;
	std::vector<const File *> owner;
	std::vector<int> blockIndex;
	Bytes namesText; // contents of NAZWY.TXT: the shortened names
	std::string openName;
	std::ifstream stream;
	std::map<int, Bytes> pending; // written blocks that are not in a file yet
	std::set<int> allocated;
	bool dirty = false; // blocks handed out but not yet used by a directory entry

	static std::string plainName(const std::string &w) {
		std::string a = w.substr(0, 8), b = w.substr(8);
		a.erase(a.find_last_not_of(' ') + 1);
		b.erase(b.find_last_not_of(' ') + 1);
		return b.empty() ? a : a + "." + b;
	}
	bool backup(const fs::path &p) { // moves a file to .kopie/
		std::error_code e;
		if (fs::file_size(p, e) == 0 && !e) return fs::remove(p, e);
		fs::path k = root / ".kopie";
		fs::create_directory(k, e);
		char t[32];
		time_t c = time(nullptr);
		strftime(t, sizeof t, "%Y%m%d-%H%M%S", localtime(&c));
		for (int i = 0; i < 1000; i++) {
			fs::path c2 = k / (std::string(t) + (i ? "-" + std::to_string(i) : "") + " " + p.filename().string());
			if (fs::exists(c2, e)) continue;
			fs::rename(p, c2, e);
			return !e;
		}
		return false;
	}
	// the old contents are the beginning of the new ones (the file only grew): no backup needed
	static bool onlyGrew(const fs::path &p, const Bytes &t) {
		std::error_code e;
		auto n = fs::file_size(p, e);
		if (e || n > t.size()) return false;
		std::ifstream f(p, std::ios::binary);
		Bytes s(n);
		f.read((char *)s.data(), (std::streamsize)n);
		return (size_t)f.gcount() == n && std::equal(s.begin(), s.end(), t.begin());
	}
	static bool writeFile(const fs::path &p, const Bytes &b) {
		int f = open(p.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (f < 0) return false;
		size_t k = 0;
		while (k < b.size()) {
			ssize_t n = write(f, b.data() + k, b.size() - k);
			if (n <= 0) break;
			k += (size_t)n;
		}
		bool ok = k == b.size() && fsync(f) == 0;
		return close(f) == 0 && ok;
	}
	void updateOwners() {
		owner.assign(BLOCKS, nullptr);
		blockIndex.assign(BLOCKS, 0);
		for (auto &[n, p] : files)
			if (p.placed)
				for (size_t i = 0; i < p.blocks.size(); i++)
					if (p.blocks[i]) {
						owner[p.blocks[i]] = &p;
						blockIndex[p.blocks[i]] = (int)i;
					}
	}
	Bytes blockData(int block) { // contents of a block as they were before commit()
		if (pending.count(block)) return pending[block];
		Bytes b(BLOCK);
		int s = block * 4;
		for (int i = 0; i < 4; i++, s++)
			if (!readSector(SYS_TRACKS + s / SECTORS, 1 + s % SECTORS, &b[i * 512])) return {};
		return b;
	}

	static std::string cleanName(const std::string &s, size_t n) {
		std::string o;
		for (unsigned char c : s) {
			if (o.size() == n) break;
			if (isalnum(c) && c < 128)
				o += (char)toupper(c);
			else if (strchr("$#@!%&'()-_/+", c) && c && c != '/')
				o += (char)c;
			else if (c < 128)
				o += '_';
		}
		return o;
	}
	static std::string padName(const std::string &n, const std::string &r) {
		std::string s = n;
		s.resize(8, ' ');
		std::string t = r;
		t.resize(3, ' ');
		return s + t;
	}
	// 8.3 name; a shortened or repeated one gets a number: DLUGAN-1.TXT
	static std::string name83(const std::string &longName, const std::set<std::string> &taken, bool &shortened) {
		size_t k = longName.rfind('.');
		std::string a = k == std::string::npos || k == 0 ? longName : longName.substr(0, k),
		            b = k == std::string::npos || k == 0 ? "" : longName.substr(k + 1);
		std::string n = cleanName(a, 8), r = cleanName(b, 3), g = longName;
		for (auto &c : g) c = (char)toupper((unsigned char)c);
		if (n.empty()) n = "PLIK";
		std::string w = padName(n, r), shown = r.empty() ? n : n + "." + r;
		shortened = shown != g && shown + "." != g;
		for (int i = 1; (taken.count(w) || (shortened && a.size() > 8 && i == 1)) && i < 1000; i++) {
			std::string nr = "-" + std::to_string(i);
			w = padName(n.substr(0, 8 - nr.size()) + nr, r);
			shortened = true;
			if (!taken.count(w)) break;
		}
		return w;
	}

public:
	std::string report;
	bool writable = false;
	explicit Disk(fs::path k, bool z = false) : root(std::move(k)), writable(z) { refresh(); }
	const fs::path &folder() const { return root; }
	size_t fileCount() const { return files.size(); }

	// Reads the folder again. Unchanged files keep their blocks.
	bool refresh() {
		if (dirty || !pending.empty()) return false; // commit() comes first
		std::vector<std::pair<std::string, fs::directory_entry>> L;
		std::error_code e;
		for (auto &d : fs::directory_iterator(root, fs::directory_options::skip_permission_denied, e)) {
			std::error_code e2;
			auto n = d.path().filename().string();
			if (d.is_regular_file(e2) && n[0] != '.') L.push_back({ n, d });
		}
		std::sort(L.begin(), L.end(), [](auto &a, auto &b) { return a.first < b.first; });
		std::map<std::string, File> N;
		std::set<std::string> taken;
		std::string nameList;
		bool changed = false;
		// files that already have a name go first
		std::map<std::string, std::string> known;
		for (auto &[n, p] : files)
			if (!p.path.empty()) {
				known[p.path.filename().string()] = n;
			}
		for (auto &[n, d] : L)
			if (known.count(n)) taken.insert(known[n]);
		for (auto &[n, d] : L) {
			bool isShort = false;
			std::string w = known.count(n) ? known[n] : name83(n, taken, isShort);
			taken.insert(w);
			std::error_code e2;
			File p;
			p.path = d.path();
			p.length = d.file_size(e2);
			if (e2) continue;
			p.mtime = d.last_write_time(e2);
			auto s = files.find(w);
			if (s != files.end() && s->second.length == p.length && s->second.mtime == p.mtime)
				p.blocks = s->second.blocks;
			else
				changed = true;
			std::string shortName = w.substr(0, 8);
			shortName.erase(shortName.find_last_not_of(' ') + 1);
			std::string r = w.substr(8);
			r.erase(r.find_last_not_of(' ') + 1);
			if (!r.empty()) shortName += "." + r;
			std::string G = n;
			for (auto &c : G) c = (char)toupper((unsigned char)c);
			if (shortName != G)
				nameList += shortName + std::string(14 - std::min<size_t>(13, shortName.size()), ' ') + n + "\r\n";
			N[w] = p;
		}
		if (!changed && N.size() == files.size() - (files.count("NAZWY   TXT") && files["NAZWY   TXT"].path.empty() ? 1 : 0) &&
		    !directory.empty())
			return false;
		if (!nameList.empty() && !N.count("NAZWY   TXT")) {
			namesText.assign(nameList.begin(), nameList.end());
			File p;
			p.length = namesText.size();
			N["NAZWY   TXT"] = p;
		}
		// assign blocks and directory entries
		owner.assign(BLOCKS, nullptr);
		blockIndex.assign(BLOCKS, 0);
		std::vector<bool> used(BLOCKS, false);
		for (int i = 0; i < DIR_BLOCKS; i++) used[i] = true;
		for (auto &[n, p] : N)
			for (int b : p.blocks) used[b] = true;
		for (int b : allocated) used[b] = true;
		directory.assign(ENTRIES * 32, 0xE5);
		int w = 0;
		report.clear();
		for (auto &[n, p] : N) {
			size_t needed = (p.length + BLOCK - 1) / BLOCK, entries = std::max<size_t>(1, (p.length + 16383) / 16384);
			if (p.blocks.size() != needed) {
				p.blocks.clear();
				size_t freeBlocks = std::count(used.begin(), used.end(), false);
				if (needed > freeBlocks || w + (int)entries > ENTRIES) {
					report += "nie miesci sie: " + n + "\n";
					continue;
				}
				for (int b = DIR_BLOCKS; b < BLOCKS && p.blocks.size() < needed; b++)
					if (!used[b]) {
						used[b] = true;
						p.blocks.push_back(b);
					}
			} else if (w + (int)entries > ENTRIES) {
				report += "nie miesci sie: " + n + "\n";
				continue;
			}
			size_t records = (p.length + 127) / 128;
			for (size_t x = 0; x < entries; x++, w++) {
				uint8_t *q = &directory[w * 32];
				memset(q, 0, 32);
				memcpy(q + 1, n.data(), 11);
				if (!writable || p.path.empty()) q[9] |= 0x80; // R/O
				q[12] = x & 31;
				q[14] = x >> 5;
				q[15] = (uint8_t)std::min<size_t>(128, records - x * 128);
				for (size_t i = 0; i < 8 && x * 8 + i < p.blocks.size(); i++) {
					int b = p.blocks[x * 8 + i];
					q[16 + 2 * i] = b & 255;
					q[17 + 2 * i] = b >> 8;
				}
			}
			p.placed = true;
		}
		files.swap(N);
		updateOwners();
		openName.clear();
		return true;
	}
	// 512-byte sector; tracks count from 0 including the system ones, sectors from 1
	bool readSector(int track, int sector, uint8_t *b) {
		memset(b, 0xE5, 512);
		if (sector < 1 || sector > SECTORS || track < 0 || track >= 160) return false;
		if (track < SYS_TRACKS) return true;
		size_t offset = (size_t)((track - SYS_TRACKS) * SECTORS + sector - 1) * 512;
		int block = (int)(offset / BLOCK);
		size_t w = offset % BLOCK;
		if (offset == 0) refresh();
		if (offset < directory.size()) {
			memcpy(b, &directory[offset], 512);
			return true;
		}
		if (pending.count(block)) {
			memcpy(b, &pending[block][w], 512);
			return true;
		}
		if (block >= BLOCKS || !owner[block]) return true;
		const File &p = *owner[block];
		size_t pos = (size_t)blockIndex[block] * BLOCK + w;
		memset(b, 0x1A, 512);
		if (pos >= p.length) return true;
		size_t n = std::min<size_t>(512, p.length - pos);
		if (p.path.empty()) {
			memcpy(b, &namesText[pos], n);
			return true;
		}
		if (openName != p.path.string()) {
			stream.close();
			stream.clear();
			stream.open(p.path, std::ios::binary);
			openName = p.path.string();
		}
		stream.clear();
		stream.seekg((std::streamoff)pos);
		stream.read((char *)b, (std::streamsize)n);
		if ((size_t)stream.gcount() != n) {
			openName.clear();
			return false;
		}
		return true;
	}
	// sector write; false = write protected
	bool writeSector(int track, int sector, const uint8_t *b) {
		if (!writable || sector < 1 || sector > SECTORS || track < SYS_TRACKS || track >= 160) return false;
		size_t offset = (size_t)((track - SYS_TRACKS) * SECTORS + sector - 1) * 512;
		int block = (int)(offset / BLOCK);
		if (offset < directory.size()) {
			for (int e = 0; e < 512; e += 32) {
				if (b[e] == 0xE5) continue;
				if (b[e] != 0) return false; // user 0 only
				for (int i = 16; i < 32; i += 2) {
					int v = b[e + i] | b[e + i + 1] << 8;
					if (v && (v < DIR_BLOCKS || v >= BLOCKS)) return false;
				}
			}
			if (memcmp(&directory[offset], b, 512)) {
				memcpy(&directory[offset], b, 512);
				dirty = true;
			}
			return true;
		}
		if (block >= BLOCKS) return false;
		if (!pending.count(block)) {
			Bytes s = blockData(block);
			if (s.empty()) return false;
			pending[block] = s;
		}
		memcpy(&pending[block][offset % BLOCK], b, 512);
		return true;
	}
	int allocate() { // number of a free block, or 0
		if (!writable) return 0;
		std::set<int> z = allocated;
		for (int e = 0; e < ENTRIES * 32; e += 32)
			if (directory[e] != 0xE5)
				for (int i = 16; i < 32; i += 2) z.insert(directory[e + i] | directory[e + i + 1] << 8);
		for (int b = DIR_BLOCKS; b < BLOCKS; b++)
			if (!z.count(b)) {
				allocated.insert(b);
				pending[b] = Bytes(BLOCK, 0x1A);
				return b;
			}
		return 0;
	}
	void newSession() {
		commit();
		allocated.clear();
		pending.clear();
	}
	// Compares the CP/M directory with the files and applies the changes to the card. Returns a report.
	std::string commit() {
		if (!dirty && pending.empty()) return "";
		struct Entry {
			std::map<int, std::pair<int, std::vector<int>>> ex;
		};
		std::map<std::string, Entry> K;
		std::string o;
		for (int e = 0; e < ENTRIES * 32; e += 32)
			if (directory[e] != 0xE5) {
				std::string n;
				for (int i = 1; i < 12; i++) n += (char)(directory[e + i] & 127);
				std::vector<int> b;
				for (int i = 16; i < 32; i += 2) b.push_back(directory[e + i] | directory[e + i + 1] << 8);
				K[n].ex[(directory[e + 12] & 31) + 32 * (directory[e + 14] & 63)] = { directory[e + 15], b };
			}
		std::map<std::string, File> N;
		std::map<std::string, Bytes> contents;
		std::set<std::string> renamed;
		for (auto &[n, w] : K) {
			std::vector<int> block;
			size_t records = 0;
			for (auto &[x, p] : w.ex) {
				block.resize((size_t)x * 8, 0);
				block.insert(block.end(), p.second.begin(), p.second.end());
				records = (size_t)x * 128 + std::min(128, p.first);
			}
			size_t needed = (records + 15) / 16;
			block.resize(needed, 0);
			auto s = files.find(n);
			bool same =
			    s != files.end() && s->second.placed && s->second.blocks == block && (s->second.length + 127) / 128 == records;
			bool touched = std::any_of(block.begin(), block.end(), [&](int b) { return pending.count(b) > 0; });
			if (same && !touched) {
				N[n] = s->second;
				continue;
			}
			// only the name has changed: same blocks, nothing written
			if (!touched && !block.empty()) {
				bool done = false;
				for (auto &[m, p] : files)
					if (p.placed && !p.path.empty() && !K.count(m) && p.blocks == block && (p.length + 127) / 128 == records &&
					    !renamed.count(m)) {
						fs::path c = root / plainName(n);
						std::error_code e;
						if (fs::exists(c, e) && !backup(c)) break;
						fs::rename(p.path, c, e);
						if (e) break;
						renamed.insert(m);
						File q = p;
						q.path = c;
						N[n] = q;
						o += "zmiana nazwy: " + plainName(m) + " -> " + plainName(n) + "\n";
						done = true;
						break;
					}
				if (done) continue;
			}
			Bytes t;
			bool failed = false;
			for (int b : block) {
				Bytes x = b ? blockData(b) : Bytes(BLOCK, 0);
				if (x.empty()) failed = true;
				t.insert(t.end(), x.begin(), x.end());
			}
			if (failed) {
				o += "BLAD odczytu bloku: " + plainName(n) + "\n";
				continue;
			}
			t.resize(records * 128);
			contents[n] = t;
			File q;
			q.blocks = block;
			q.placed = true;
			if (s != files.end()) q.path = s->second.path;
			N[n] = q;
		}
		bool ok = o.find("BLAD") == std::string::npos;
		for (auto &[n, t] : contents) {
			File &q = N[n];
			fs::path c = q.path.empty() ? root / plainName(n) : q.path, tmp = root / ".zapis.tmp";
			std::error_code e;
			if (!writeFile(tmp, t) || (fs::exists(c, e) && !onlyGrew(c, t) && !backup(c)) || (fs::rename(tmp, c, e), e)) {
				o += "BLAD zapisu: " + plainName(n) + "\n";
				ok = false;
				continue;
			}
			q.path = c;
			q.length = t.size();
			o += "zapis: " + c.filename().string() + " (" + std::to_string(t.size()) + ")\n";
		}
		if (!ok) return o; // the changes stay in memory and are tried again later
		for (auto &[n, p] : files)
			if (p.placed && !p.path.empty() && !N.count(n) && !renamed.count(n)) {
				std::error_code e;
				if (fs::exists(p.path, e) && backup(p.path))
					o += "usuniety (jest w .kopie): " + p.path.filename().string() + "\n";
			}
		for (auto &[n, p] : files)
			if (!p.placed && !N.count(n)) N[n] = p; // files that did not fit
		for (auto &[n, p] : N) {
			std::error_code e;
			if (!p.path.empty()) {
				p.length = fs::file_size(p.path, e);
				p.mtime = fs::last_write_time(p.path, e);
			}
			for (int b : p.blocks) {
				allocated.erase(b);
				pending.erase(b);
			}
		}
		for (auto i = pending.begin(); i != pending.end();)
			if (!allocated.count(i->first))
				i = pending.erase(i);
			else
				++i;
		files.swap(N);
		updateOwners();
		openName.clear();
		dirty = false;
		return o;
	}
};
