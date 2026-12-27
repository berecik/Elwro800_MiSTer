// TNFS client (the file server protocol of FujiNet, UDP port 16384): connect, list a folder, download a file.
// Everything here blocks, so it runs in the worker thread of fuji.h.
#pragma once
#include "disk.h"
#include <arpa/inet.h>
#include <cerrno>
#include <functional>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
struct TnfsEntry {
	std::string name;
	bool folder = false;
	uint32_t size = 0;
};
class Tnfs {
	int s = -1;
	uint16_t id = 0;
	uint8_t seq = 0;

	static long ms() {
		timespec t;
		clock_gettime(CLOCK_MONOTONIC, &t);
		return t.tv_sec * 1000L + t.tv_nsec / 1000000;
	}
	// one request, one reply; false = no answer. The reply starts with the status byte.
	bool ask(uint8_t cmd, const Bytes &b, Bytes &out) {
		if (s < 0) return false;
		seq++;
		Bytes p = { (uint8_t)id, (uint8_t)(id >> 8), seq, cmd };
		p.insert(p.end(), b.begin(), b.end());
		for (int attempt = 0; attempt < 5 && !stopped(); attempt++) {
			send(s, p.data(), p.size(), 0);
			long end = ms() + 1000 + attempt * 500;
			while (!stopped()) {
				long left = end - ms();
				if (left <= 0) break;
				pollfd f{ s, POLLIN, 0 };
				if (poll(&f, 1, (int)std::min(left, 200L)) <= 0) continue;
				uint8_t r[2048];
				ssize_t n = recv(s, r, sizeof r, 0);
				if (n < 0) { // the computer answers, but it has no TNFS server
					if (errno == ECONNREFUSED) return false;
					continue;
				}
				if (n < 5 || r[2] != seq || r[3] != cmd) continue; // an old or foreign packet
				if (r[4] == 7 && n >= 7) {                         // busy: the server says how long to wait
					usleep((useconds_t)std::min(r[5] | r[6] << 8, 2000) * 1000);
					break;
				}
				if (cmd == 0) id = (uint16_t)(r[0] | r[1] << 8);
				out.assign(r + 4, r + n);
				return true;
			}
		}
		return false;
	}
	static void text(Bytes &b, const std::string &t) {
		b.insert(b.end(), t.begin(), t.end());
		b.push_back(0);
	}

public:
	enum Result { OK, NO_ANSWER, REFUSED, TOO_BIG };
	std::function<bool()> stopped = [] { return false; };
	~Tnfs() { disconnect(); }
	bool connected() const { return s >= 0; }

	// A static program cannot use the system's name service, so the question goes straight to the DNS server.
	static bool resolve(const std::string &name, in_addr &a, const char *config = "/etc/resolv.conf") {
		if (inet_aton(name.c_str(), &a)) return true;
		std::ifstream f(config);
		std::string line;
		uint16_t number = (uint16_t)(ms() ^ (getpid() << 4));
		Bytes q = { (uint8_t)(number >> 8), (uint8_t)number, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0 };
		for (size_t i = 0; i <= name.size();) {
			size_t k = std::min(name.find('.', i), name.size());
			if (k == i || k - i > 63) return false;
			q.push_back((uint8_t)(k - i));
			q.insert(q.end(), name.begin() + (long)i, name.begin() + (long)k);
			i = k + 1;
		}
		for (uint8_t c : { 0, 0, 1, 0, 1 }) q.push_back(c);
		while (std::getline(f, line)) {
			char ip[64];
			sockaddr_in d{};
			if (sscanf(line.c_str(), "nameserver %63s", ip) != 1 || !inet_aton(ip, &d.sin_addr)) continue;
			d.sin_family = AF_INET;
			d.sin_port = htons(53);
			int u = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
			if (u < 0) return false;
			timeval t{ 2, 0 };
			setsockopt(u, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
			bool good = false;
			if (!connect(u, (sockaddr *)&d, sizeof d))
				for (int attempt = 0; attempt < 2 && !good; attempt++) {
					uint8_t r[1500];
					send(u, q.data(), q.size(), 0);
					ssize_t n = recv(u, r, sizeof r, 0);
					if (n > 12 && r[0] == q[0] && r[1] == q[1]) good = answer(r, (size_t)n, a);
				}
			close(u);
			if (good) return true;
		}
		return false;
	}
	static bool answer(const uint8_t *r, size_t n, in_addr &a) { // the first A record of a DNS reply
		size_t i = 12;
		int questions = r[4] << 8 | r[5], answers = r[6] << 8 | r[7];
		auto skipName = [&] {
			while (i < n && r[i] && (r[i] & 0xC0) != 0xC0) i += r[i] + 1u;
			i += i < n && r[i] ? 2 : 1;
		};
		while (questions-- > 0) {
			skipName();
			i += 4;
		}
		while (answers-- > 0) {
			skipName();
			if (i + 10 > n) return false;
			int type = r[i] << 8 | r[i + 1], len = r[i + 8] << 8 | r[i + 9];
			i += 10;
			if (i + (size_t)len > n) return false;
			if (type == 1 && len == 4) {
				memcpy(&a, r + i, 4);
				return true;
			}
			i += (size_t)len;
		}
		return false;
	}

	Result connectTo(const std::string &host, int port = 16384) {
		disconnect();
		sockaddr_in d{};
		if (!resolve(host, d.sin_addr)) return NO_ANSWER;
		d.sin_family = AF_INET;
		d.sin_port = htons((uint16_t)port);
		s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
		if (s < 0 || connect(s, (sockaddr *)&d, sizeof d)) return NO_ANSWER;
		id = 0;
		Bytes b = { 2, 1 }, r; // protocol 1.2
		text(b, "/");
		text(b, "");
		text(b, "");
		if (!ask(0, b, r)) {
			close(s);
			s = -1;
			return NO_ANSWER;
		}
		if (r[0]) {
			close(s);
			s = -1;
			return REFUSED;
		}
		return OK;
	}
	void disconnect() { // the server is told once; its answer is not needed
		if (s < 0) return;
		uint8_t p[] = { (uint8_t)id, (uint8_t)(id >> 8), ++seq, 1 };
		send(s, p, 4, 0);
		close(s);
		s = -1;
	}
	Result list(const std::string &folder, std::vector<TnfsEntry> &out, size_t limit) {
		out.clear();
		Bytes b = { 0, 0, 0, 0, 0 }, r;
		text(b, folder);
		if (!ask(0x17, b, r)) return NO_ANSWER;
		if (r[0] == 0 && r.size() >= 2) {
			uint8_t h = r[1];
			bool end = false;
			while (!end && out.size() < limit) {
				if (!ask(0x18, { h, 0 }, r)) return NO_ANSWER;
				if (r[0] || r.size() < 5) break;
				int count = r[1];
				end = r[2] & 1;
				size_t i = 5;
				while (count-- > 0 && i + 13 < r.size()) {
					TnfsEntry w;
					w.folder = r[i] & 1;
					w.size = r[i + 1] | r[i + 2] << 8 | r[i + 3] << 16 | (uint32_t)r[i + 4] << 24;
					i += 13;
					while (i < r.size() && r[i]) w.name += (char)r[i++];
					i++;
					if (!w.name.empty() && w.name != "." && w.name != "..") out.push_back(w);
				}
			}
			ask(0x12, { h }, r);
			return OK;
		}
		// an old server without OPENDIRX: names one by one, then STAT
		b.clear();
		text(b, folder);
		if (!ask(0x10, b, r)) return NO_ANSWER;
		if (r[0] || r.size() < 2) return REFUSED;
		uint8_t h = r[1];
		while (out.size() < limit) {
			if (!ask(0x11, { h }, r)) return NO_ANSWER;
			if (r[0]) break;
			TnfsEntry w;
			for (size_t i = 1; i < r.size() && r[i]; i++) w.name += (char)r[i];
			if (w.name.empty() || w.name[0] == '.') continue;
			Bytes q, z;
			text(q, folder + (folder.back() == '/' ? "" : "/") + w.name);
			if (!ask(0x24, q, z)) return NO_ANSWER;
			if (!z[0] && z.size() >= 11) {
				w.folder = (z[2] & 0xF0) == 0x40; // the mode as in Unix
				w.size = z[7] | z[8] << 8 | z[9] << 16 | (uint32_t)z[10] << 24;
			}
			out.push_back(w);
		}
		ask(0x12, { h }, r);
		std::stable_sort(out.begin(), out.end(), [](auto &x, auto &y) { return x.folder != y.folder ? x.folder : x.name < y.name; });
		return OK;
	}
	Result download(const std::string &path, Bytes &out, size_t limit, const std::function<void(size_t)> &progress) {
		out.clear();
		Bytes b = { 1, 0, 0, 0 }, r; // read only
		text(b, path);
		if (!ask(0x29, b, r)) return NO_ANSWER;
		if (r[0] || r.size() < 2) return REFUSED;
		uint8_t h = r[1];
		Result w = OK;
		while (true) {
			if (!ask(0x21, { h, 0, 2 }, r)) return NO_ANSWER;
			if (r[0] == 0x21) break; // end of the file
			size_t n = r.size() >= 3 ? (size_t)(r[1] | r[2] << 8) : 0;
			if (r[0] || n + 3 > r.size()) {
				w = REFUSED;
				break;
			}
			if (!n) break;
			if (out.size() + n > limit) {
				w = TOO_BIG;
				break;
			}
			out.insert(out.end(), r.begin() + 3, r.begin() + 3 + (long)n);
			progress(out.size());
		}
		ask(0x23, { h }, r);
		return w;
	}
};
