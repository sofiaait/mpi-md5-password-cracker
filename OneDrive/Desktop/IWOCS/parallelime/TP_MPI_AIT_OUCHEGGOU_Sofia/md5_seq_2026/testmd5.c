#include <stdio.h>
#include <string.h>

#include "md5.h"

int main(int argc, char *argv[]) {
	uint8_t digest[16];
	int i;

	if (argc != 2) {
		fprintf(stderr, "Usage : %s <chaine>\n", argv[0]);
		return 1;
	}

	md5sum(argv[1], strlen(argv[1]), digest);
	for (i = 0; i < 16; i++)
		printf("%02x", digest[i]);
	printf("\n");
	return 0;
}