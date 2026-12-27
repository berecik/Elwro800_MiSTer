/* WEBGET.COM: shows a page from the internet through FujiNet, on any CP/M computer with the FujiNet S-100 ports.
 * Usage: WEBGET http://host/path  CP/M changes the command line to capital letters, so the address is changed back to small ones;
 * ^ before a letter keeps it capital: WEBGET http://host/^README.txt
 *  Build: junet/examples/build.sh (z88dk and fujinet-lib) */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fujinet-fuji.h"
#include "fujinet-network.h"

static char url[160];
static uint8_t buf[257];
static AdapterConfig cfg;

int main(int argc, char **argv)
{
	int n;
	char *p;
	uint8_t err;
	if (network_init() != FN_ERR_OK || !fuji_get_adapter_config(&cfg)) {
		puts("FujiNet does not answer.");
		return 1;
	}
	printf("FujiNet %s, %u.%u.%u.%u\n", cfg.fn_version, cfg.localIP[0], cfg.localIP[1], cfg.localIP[2], cfg.localIP[3]);
	if (argc < 2) {
		puts("Usage: WEBGET http://host/path");
		return 0;
	}
	strcpy(url, "N:");
	for (p = argv[1], n = 2; *p && n < (int)sizeof url - 1; p++) {
		if (*p == '^' && p[1]) p++;
		else if (*p >= 'A' && *p <= 'Z') {
			url[n++] = *p + 32;
			continue;
		}
		url[n++] = *p;
	}
	url[n] = 0;
	err = network_open(url, OPEN_MODE_HTTP_GET, OPEN_TRANS_CRLF);
	if (err != FN_ERR_OK) {
		printf("Cannot open the address, error %u\n", err);
		return 1;
	}
	while ((n = network_read(url, buf, 256)) > 0) {
		buf[n] = 0;
		printf("%s", buf);
	}
	network_close(url);
	return 0;
}
