// FujiNet file servers (TNFS) for CP/J: the FUJI.COM program. The computer asks with a line of text; the network work runs in a
// worker thread, because the bridge in the core waits only 1.2 s for a reply. Until the result is ready the reply is "ask again".
#pragma once
#include "tapes.h"
#include "tnfs.h"
#include <chrono>
#include <mutex>
class Fuji {
public:
	enum Flag { DONE = 0, START = 1, WAIT = 2 }; // the first byte of the reply for FUJI.COM

private:
	static constexpr size_t PAGE_SIZE = 14, MAX_ENTRIES = 5000, MAX_FILE = 700 * 1024, MAX_TAPE = 0x40000;
	using Clock = std::chrono::steady_clock;
	struct Server {
		std::string host, label;
	};
	fs::path target, listFile, temporary;
	std::vector<Server> servers;
	std::vector<TnfsEntry> entries, shown;
	std::string host, folder;
	size_t page = 0;
	bool inServers = true;
	Tnfs net;
	std::thread worker;
	std::atomic<bool> busy{ false }, quit{ false };
	std::atomic<size_t> received{ 0 };
	std::atomic<Clock::rep> lastPoll{ 0 };
	size_t reported = 0;
	std::string result; // written by the worker before busy = false
	Tape tape;

	static std::string upper(std::string s) {
		for (auto &c : s) c = (char)toupper((unsigned char)c);
		return s;
	}
	static std::string ascii(const std::string &s, size_t n) {
		std::string o;
		for (unsigned char c : s)
			if ((c & 0xC0) != 0x80) o += c < 32 || c > 126 || c == '$' ? '_' : (char)c;
		return o.size() > n ? o.substr(0, n - 1) + "~" : o;
	}
	static bool isProgram(const std::string &n) { // something SPEC could start
		auto r = upper(fs::path(n).extension().string());
		return r == ".TAP" || r == ".TZX" || r == ".SNA" || r == ".Z80";
	}
	void loadServers() {
		servers.clear();
		std::ifstream f(listFile);
		std::string l;
		while (std::getline(f, l)) {
			l.erase(std::find(l.begin(), l.end(), '\r'), l.end());
			size_t a = l.find_first_not_of(" \t");
			if (a == std::string::npos || l[a] == '#') continue;
			size_t b = std::min(l.find_first_of(" \t", a), l.size()), c = l.find_first_not_of(" \t", b);
			servers.push_back({ l.substr(a, b - a), c == std::string::npos ? "" : l.substr(c) });
		}
		if (servers.empty()) servers = { { "tnfs.fujinet.online", "FujiNet" } };
	}
	std::string showServers() {
		loadServers();
		inServers = true;
		std::string o = "Serwery FujiNet:\r\n";
		char s[100];
		for (size_t i = 0; i < servers.size() && i < 12; i++) {
			snprintf(s, sizeof s, "%3zu %s  %s\r\n", i + 1, ascii(servers[i].host, 28).c_str(), ascii(servers[i].label, 26).c_str());
			o += s;
		}
		return o + "FUJI numer = wejdz, FUJI ? = pomoc\r\n";
	}
	static std::string help() {
		return "FUJI          lista serwerow\r\n"
		       "FUJI numer    otwiera serwer, katalog lub plik z ostatniej listy;\r\n"
		       "              tasme i migawke ZX Spectrum uruchamia,\r\n"
		       "              inny plik zapisuje na dysku B:\r\n"
		       "FUJI G numer  zapisuje plik na dysku B:, takze tasme\r\n"
		       "FUJI tekst    szuka nazwy w otwartym katalogu\r\n"
		       "FUJI +        nastepna strona listy\r\n"
		       "FUJI .        caly otwarty katalog\r\n"
		       "FUJI ..       katalog wyzej\r\n"
		       "FUJI //adres  dowolny serwer TNFS\r\n"
		       "Wlasna lista serwerow: plik Siec/fujinet.txt na karcie SD\r\n";
	}
	std::string showPage() const {
		std::string o = ascii(host + folder, 60) + "\r\n";
		char s[100];
		size_t from = page * PAGE_SIZE;
		for (size_t i = from; i < shown.size() && i < from + PAGE_SIZE; i++) {
			auto &w = shown[i];
			std::string size = w.folder ? "<kat>" : w.size < 10000 ? std::to_string(w.size) : std::to_string((w.size + 1023) / 1024) + "K";
			snprintf(s, sizeof s, "%4zu %6s %s%s\r\n", i + 1, size.c_str(), ascii(w.name, 42).c_str(), !w.folder && isProgram(w.name) ? " *" : "");
			o += s;
		}
		snprintf(s, sizeof s, "Razem %zu%s\r\n", shown.size(), from + PAGE_SIZE < shown.size() ? ", FUJI + = dalej" : "");
		return o + s;
	}
	std::string failure(Tnfs::Result r) const {
		return r == Tnfs::NO_ANSWER ? "Serwer nie odpowiada: " + ascii(host, 40) + "\r\n"
		       : r == Tnfs::TOO_BIG ? "Plik jest za duzy.\r\n"
		                            : "Serwer odmowil.\r\n";
	}
	template <class F> void background(F f) {
		if (worker.joinable()) worker.join();
		received = reported = 0;
		tape = {};
		result.clear();
		lastPoll = Clock::now().time_since_epoch().count();
		busy = true;
		worker = std::thread([this, f] {
			result = f();
			busy = false;
		});
	}
	std::string openFolder(const std::string &h, const std::string &f) { // in the worker
		if (h != host || !net.connected()) {
			host = h;
			size_t k = h.find(':');
			if (auto r = net.connectTo(h.substr(0, k), k == std::string::npos ? 16384 : atoi(h.c_str() + k + 1))) return failure(r);
		}
		std::vector<TnfsEntry> n;
		auto r = net.list(f, n, MAX_ENTRIES);
		if (r == Tnfs::REFUSED || r == Tnfs::NO_ANSWER) { // the server may have forgotten the session
			size_t k = h.find(':');
			r = net.connectTo(h.substr(0, k), k == std::string::npos ? 16384 : atoi(h.c_str() + k + 1));
			if (!r) r = net.list(f, n, MAX_ENTRIES);
		}
		if (r) return failure(r);
		folder = f;
		entries = shown = n;
		page = 0;
		inServers = false;
		return showPage();
	}
	std::string fetch(const TnfsEntry &w, bool keep) { // in the worker
		bool start = !keep && isProgram(w.name);
		Bytes b;
		auto r = net.download(folder + (folder.back() == '/' ? "" : "/") + w.name, b, start ? MAX_TAPE : MAX_FILE,
		                      [this](size_t n) { received = n; });
		if (r) {
			if (r != Tnfs::TOO_BIG) net.disconnect();
			return failure(r);
		}
		if (w.size && b.size() != w.size) return "Plik przyszedl niecaly, sprobuj jeszcze raz.\r\n";
		std::error_code e;
		// the name comes from a foreign computer: no folders, no hidden files
		std::string name;
		for (unsigned char c : w.name) name += c < 32 || strchr("/\\:*?\"<>|", c) ? '_' : (char)c;
		if (name[0] == '.') name[0] = '_';
		if (start) {
			fs::path p = temporary / ("elwro-fuji" + fs::path(name).extension().string());
			std::ofstream(p, std::ios::binary).write((char *)b.data(), (std::streamsize)b.size());
			TapeIndex::loadPath(p, tape);
			fs::remove(p, e);
			return tape.data.empty() ? "Tego pliku nie da sie uruchomic: " + ascii(name, 40) + "\r\n" : "Uruchamiam: " + ascii(name, 50) + "\r\n";
		}
		fs::path p = target / name;
		for (int i = 2; fs::exists(p, e); i++) { // never over an existing file
			if (loadFile(p, b.size() + 1) == b) return "Ten plik juz jest na dysku B: " + ascii(p.filename().string(), 40) + "\r\n";
			p = target / (fs::path(name).stem().string() + " " + std::to_string(i) + fs::path(name).extension().string());
		}
		fs::path tmp = target / ".fuji.tmp";
		std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
		f.write((char *)b.data(), (std::streamsize)b.size());
		f.close();
		if (!f || (fs::rename(tmp, p, e), e)) {
			fs::remove(tmp, e);
			return "Nie moge zapisac pliku na karcie.\r\n";
		}
		return "Zapisany na dysku B: (" + std::to_string(b.size()) + " bajtow): " + ascii(p.filename().string(), 40) + "\r\n";
	}
	Flag now(std::string &o, const std::string &t) {
		o = t;
		return DONE;
	}

public:
	// target: folder of disk B:, listFile: servers (one per line: address description), temporary: folder for a moment
	void setup(fs::path t, fs::path l, fs::path tmp = "/tmp") {
		target = std::move(t);
		listFile = std::move(l);
		temporary = std::move(tmp);
		net.stopped = [this] { // also when the computer has stopped asking (reset)
			return quit || Clock::now().time_since_epoch() - Clock::duration(lastPoll.load()) > std::chrono::seconds(15);
		};
	}
	~Fuji() {
		quit = true;
		if (worker.joinable()) worker.join();
	}
	// a new command
	Flag command(const std::string &line, std::string &o) {
		if (busy) return now(o, "Poprzednie polecenie jeszcze trwa, sprobuj za chwile.\r\n");
		size_t a = line.find_first_not_of(' ');
		std::string q = a == std::string::npos ? "" : line.substr(a, line.find_last_not_of(' ') - a + 1);
		if (q.empty()) return now(o, showServers());
		if (q == "?") return now(o, help());
		if (q.rfind("//", 0) == 0) {
			std::string h;
			for (char c : q.substr(2))
				if (isalnum((unsigned char)c) || strchr(".-:", c)) h += (char)tolower((unsigned char)c);
			if (h.empty()) return now(o, help());
			background([this, h] { return openFolder(h, "/"); });
			return poll(o);
		}
		bool keep = false;
		std::string n = q;
		if (toupper((unsigned char)q[0]) == 'G' && q.size() > 1 && q[1] == ' ') {
			keep = true;
			n = q.substr(q.find_first_not_of(' ', 1));
		}
		bool number = n.size() < 6 && n.find_first_not_of("0123456789") == std::string::npos;
		if (inServers) {
			if (servers.empty()) loadServers();
			size_t k = number ? (size_t)atoi(n.c_str()) : 0;
			if (keep || k < 1 || k > servers.size()) return now(o, "Najpierw wybierz serwer.\r\n" + showServers());
			std::string h = servers[k - 1].host;
			background([this, h] { return openFolder(h, "/"); });
			return poll(o);
		}
		if (q == "+") {
			if ((page + 1) * PAGE_SIZE >= shown.size()) return now(o, "To juz koniec listy.\r\n");
			page++;
			return now(o, showPage());
		}
		if (q == ".") {
			shown = entries;
			page = 0;
			return now(o, showPage());
		}
		if (q == "..") {
			if (folder == "/") return now(o, showServers());
			std::string f = folder.substr(0, folder.rfind('/'));
			if (f.empty()) f = "/";
			background([this, f] { return openFolder(host, f); });
			return poll(o);
		}
		if (number) {
			size_t k = (size_t)atoi(n.c_str());
			if (k < 1 || k > shown.size()) return now(o, "Nie ma takiej pozycji.\r\n");
			TnfsEntry w = shown[k - 1];
			if (w.folder) {
				std::string f = folder + (folder == "/" ? "" : "/") + w.name;
				background([this, f] { return openFolder(host, f); });
			} else {
				if (w.size > (!keep && isProgram(w.name) ? MAX_TAPE : MAX_FILE)) return now(o, failure(Tnfs::TOO_BIG));
				background([this, w, keep] { return fetch(w, keep); });
			}
			return poll(o);
		}
		std::vector<TnfsEntry> W;
		std::string u = upper(q);
		for (auto &w : entries)
			if (upper(w.name).find(u) != std::string::npos) W.push_back(w);
		if (W.empty()) return now(o, "Nie ma takiej nazwy w tym katalogu.\r\n");
		shown = W;
		page = 0;
		return now(o, showPage());
	}
	// "is it ready?"; a dot for every 8 KB
	Flag poll(std::string &o) {
		lastPoll = Clock::now().time_since_epoch().count();
		if (busy) {
			size_t k = received / 8192;
			o = k > reported ? std::string(std::min<size_t>(k - reported, 40), '.') : "";
			reported = std::max(k, reported);
			return WAIT;
		}
		if (worker.joinable()) worker.join();
		o = (reported ? "\r\n" : "") + result;
		result.clear();
		return tape.data.empty() ? DONE : START;
	}
	Tape take() {
		Tape t = std::move(tape);
		tape = {};
		return t;
	}
};
