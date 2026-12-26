// junetd: udostepnia katalogi z karty SD komputerowi Elwro 800 Junior jako dyski sieci JUNET (A: do odczytu, B: do zapisu).
// Uzycie: junetd [-v] port katalogA katalogB system224 system223   (port: /dev/ttyS1, 230400 bodow)
// Dziala, dopoki wczytany jest rdzen Elwro800; uruchamia go straznik.sh.
#include "siec.h"
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
static volatile sig_atomic_t koniec = 0;
int main(int argc, char **argv) {
    Siec s; int i = 1; if (argc > 1 && std::string(argv[1]) == "-v") { s.slad = true; i++; }
    if (argc - i != 5) { fprintf(stderr, "uzycie: junetd [-v] port katalogA katalogB system224 system223\n"); return 2; }
    int f = open(argv[i], O_RDWR | O_NOCTTY); if (f < 0) { perror(argv[i]); return 1; }
    termios t{}; if (tcgetattr(f, &t)) { perror("tcgetattr"); return 1; }
    cfmakeraw(&t); t.c_cflag |= CLOCAL | CREAD; t.c_cflag &= ~(CRTSCTS | CSTOPB | PARENB); t.c_cc[VMIN] = 1; t.c_cc[VTIME] = 0; cfsetispeed(&t, B230400); cfsetospeed(&t, B230400);
    if (tcsetattr(f, TCSANOW, &t)) { perror("tcsetattr"); return 1; }
    tcflush(f, TCIOFLUSH);
    struct sigaction a{}; a.sa_handler = [](int) { koniec = 1; }; sigaction(SIGTERM, &a, nullptr); sigaction(SIGINT, &a, nullptr);
    s.nadaj = [f](const Bajty &b) { for (size_t k = 0; k < b.size();) { ssize_t n = write(f, b.data() + k, b.size() - k); if (n > 0) k += (size_t)n; else if (errno != EINTR) { perror("write"); exit(1); } } };
    for (int d = 0; d < 2; d++) { std::error_code e; if (fs::is_directory(argv[i + 1 + d], e)) { s.dyski[d] = std::make_unique<Dysk>(argv[i + 1 + d], d == 1); fprintf(stderr, "%c: %s, plikow %zu\n%s", 'A' + d, argv[i + 1 + d], s.dyski[d]->ile(), s.dyski[d]->opis.c_str()); } else fprintf(stderr, "%c: brak katalogu %s\n", 'A' + d, argv[i + 1 + d]); }
    s.ccp = wczytaj(argv[i + 3], 0x1700); if (s.ccp.size() != 0x1700) fprintf(stderr, "brak lub zly plik systemu: %s\n", argv[i + 3]);
    s.ccp23 = wczytaj(argv[i + 4], 0x1600); if (s.ccp23.size() != 0x1600) fprintf(stderr, "brak lub zly plik systemu: %s\n", argv[i + 4]);
    uint8_t b[256];
    while (!koniec) { pollfd p{f, POLLIN, 0}; int n = poll(&p, 1, 1000); if (n < 0 && errno != EINTR) break; if (n > 0) { ssize_t k = read(f, b, sizeof b); if (k <= 0 && errno != EINTR) break; for (ssize_t j = 0; j < k; j++) s.odbierz(b[j]); } }
    s.zatwierdz(); return 0;
}
