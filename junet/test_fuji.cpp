// test_fuji FOLDER SERVERLIST command...: runs FUJI commands the way FUJI.COM does (ask, then ask again until ready)
#include "fuji.h"
int main(int argc, char **v) {
	if (argc < 4) return 2;
	Fuji f;
	f.setup(v[1], v[2], v[1]);
	int bad = 0;
	for (int i = 3; i < argc; i++) {
		std::string o;
		printf("> FUJI %s\n", v[i]);
		int w = f.command(v[i], o);
		while (true) {
			if (o.size() > 899) bad++, puts("ZA DLUGIE");
			fputs(o.c_str(), stdout);
			fflush(stdout);
			if (w != Fuji::WAIT) break;
			usleep(100000);
			w = f.poll(o);
		}
		if (w == Fuji::START) {
			auto t = f.take();
			printf("[start: %zu bajtow, %s]\n", t.data.size(), t.snapshot ? "migawka" : t.tzx ? "TZX" : "TAP");
		}
	}
	return bad;
}
