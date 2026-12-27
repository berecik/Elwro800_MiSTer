// junetd: serves folders of the SD card to an Elwro 800 Junior as JUNET network disks (A: read only, B: writable).
// Usage: junetd [-v] port folderA folderB system224 system223 [tape folder...]   (port: /dev/ttyS1, 230400 baud)
// It runs while the Elwro800 core is loaded; junetd_watcher.sh starts it.
#include "network.h"
#include "pipes.h"
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <sys/file.h>
#include <termios.h>
#include <unistd.h>
static volatile sig_atomic_t quit = 0, startRequest = 0;
int main(int argc, char **argv) {
	Network s;
	int i = 1;
	if (argc > 1 && std::string(argv[1]) == "-v") {
		s.trace = true;
		i++;
	}
	if (argc - i < 5) {
		fprintf(stderr, "uzycie: junetd [-v] port katalogA katalogB system224 system223 [katalog tasm...]\n");
		return 2;
	}
	int f = open(argv[i], O_RDWR | O_NOCTTY);
	if (f < 0) {
		perror(argv[i]);
		return 1;
	}
	// two programs on one port would take each other's bytes
	if (flock(f, LOCK_EX | LOCK_NB)) {
		fprintf(stderr, "junetd juz dziala na %s\n", argv[i]);
		return 1;
	}
	termios t{};
	if (tcgetattr(f, &t)) {
		perror("tcgetattr");
		return 1;
	}
	cfmakeraw(&t);
	t.c_cflag |= CLOCAL | CREAD;
	t.c_cflag &= ~(CRTSCTS | CSTOPB | PARENB);
	t.c_cc[VMIN] = 1;
	t.c_cc[VTIME] = 0;
	cfsetispeed(&t, B230400);
	cfsetospeed(&t, B230400);
	if (tcsetattr(f, TCSANOW, &t)) {
		perror("tcsetattr");
		return 1;
	}
	tcflush(f, TCIOFLUSH);
	struct sigaction a{};
	a.sa_handler = [](int) { quit = 1; };
	sigaction(SIGTERM, &a, nullptr);
	sigaction(SIGINT, &a, nullptr);
	s.send = [f](const Bytes &b) {
		for (size_t k = 0; k < b.size();) {
			ssize_t n = write(f, b.data() + k, b.size() - k);
			if (n > 0)
				k += (size_t)n;
			else if (errno != EINTR) {
				perror("write");
				exit(1);
			}
		}
	};
	for (int d = 0; d < 2; d++) {
		std::error_code e;
		if (fs::is_directory(argv[i + 1 + d], e)) {
			s.disks[d] = std::make_unique<Disk>(argv[i + 1 + d], d == 1);
			fprintf(stderr, "%c: %s, plikow %zu\n%s", 'A' + d, argv[i + 1 + d], s.disks[d]->fileCount(),
			        s.disks[d]->report.c_str());
		} else
			fprintf(stderr, "%c: brak katalogu %s\n", 'A' + d, argv[i + 1 + d]);
	}
	s.ccp = loadFile(argv[i + 3], 0x1700);
	if (s.ccp.size() != 0x1700) fprintf(stderr, "brak lub zly plik systemu: %s\n", argv[i + 3]);
	s.ccp23 = loadFile(argv[i + 4], 0x1600);
	if (s.ccp23.size() != 0x1600) fprintf(stderr, "brak lub zly plik systemu: %s\n", argv[i + 4]);
	s.fuji = std::make_unique<Fuji>(); // FUJI.COM: files go to disk B:, the server list is next to its folder
	s.fuji->setup(argv[i + 2], fs::path(argv[i + 2]).parent_path() / "fujinet.txt");
	// tapes for SPEC.COM: the given folders (with subfolders, read once in the background) and the files on disks A: and B:
	TapeIndex ta;
	{
		std::vector<fs::path> k;
		for (int j = i + 5; j < argc; j++) k.push_back(argv[j]);
		ta.start(k, { argv[i + 2], argv[i + 1] });
	}
	s.findTape = [&ta](const std::string &q, Tape &t) {
		auto o = ta.search(q, t);
		fprintf(stderr, "SPEC%s: %s", q.c_str(), o.c_str());
		return o;
	};
	// kill -USR1: start the file whose path is in /tmp/elwro-start
	struct sigaction u{};
	u.sa_handler = [](int) { startRequest = 1; };
	sigaction(SIGUSR1, &u, nullptr);
	// FujiNet and terminal ports of the core. Variables: FUJINET_PORT, TERMINAL_PORT (0 = off)
	auto port = [](const char *name, int normal) { const char *v = getenv(name); return v ? atoi(v) : normal; };
	Pipes pipes;
	pipes.send = s.send;
	pipes.junet = [&s](uint8_t c) { s.receive(c); };
	pipes.fujiPort = port("FUJINET_PORT", 1985);
	pipes.termPort = port("TERMINAL_PORT", 2323);
	uint8_t b[256];
	while (!quit) {
		std::vector<pollfd> p{ { f, POLLIN, 0 } };
		pipes.addPolls(p);
		int n = poll(p.data(), p.size(), pipes.timeout());
		if (n < 0 && errno != EINTR) break;
		if (startRequest) {
			startRequest = 0;
			std::ifstream g("/tmp/elwro-start");
			std::string l;
			if (std::getline(g, l)) {
				Tape t;
				fputs(TapeIndex::loadPath(l, t).c_str(), stderr);
				s.run(t, true);
			}
		}
		if (n > 0 && p[0].revents) {
			ssize_t k = read(f, b, sizeof b);
			if (k <= 0 && errno != EINTR) break;
			for (ssize_t j = 0; j < k; j++) pipes.receive(b[j]);
		}
		pipes.step();
	}
	s.commit();
	return 0;
}
