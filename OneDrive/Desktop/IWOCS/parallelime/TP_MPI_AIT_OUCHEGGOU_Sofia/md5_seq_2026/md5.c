#include <stdint.h>
#include <string.h>

uint8_t s[] = {
	7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,
	5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,
	4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,
	6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21
};

uint8_t g[] = {
	0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
	1,  6, 11,  0,  5, 10, 15,  4,  9, 14,  3,  8, 13,  2,  7, 12,
	5,  8, 11, 14,  1,  4,  7, 10, 13,  0,  3,  6,  9, 12, 15,  2,
	0,  7, 14,  5, 12,  3, 10,  1,  8, 15,  6, 13,  4, 11,  2,  9
};

uint32_t k[] = {
	0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
	0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
	0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
	0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
	0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
	0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
	0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
	0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
	0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
	0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
	0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
	0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
	0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
	0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
	0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
	0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};


uint32_t state[4];
uint8_t buf[128];

void encode_chunk(uint32_t *chunk) {
	uint32_t a, b, c, d, f, x, tmp;
	uint8_t  i;

	a = state[0];
	b = state[1];
	c = state[2];
	d = state[3];

	for (i = 0; i < 64; i++) {
		switch(i >> 4) {
			case 0:
				f = (b & c) | (~b & d);
				break;
			case 1:
				f = (d & b) | (~d & c);
				break;
			case 2:
				f = b ^ c ^ d;
				break;
			case 3:
				f = c ^ (b | ~d);
		}
		tmp = d;
		d = c;
		c = b;
		x = a + f + k[i] + chunk[g[i]];
		b += (x << s[i]) | (x >> (32 - s[i]));
		a = tmp;
	}
	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
}

// calcule l'empreinte des length octets pointés
// par data et écrit les 16 octets du résultat dans digest (qui doit donc faire au moins 16 octets)

void md5sum(void *data, size_t length, uint8_t *digest) {
	uint32_t *msg = data;
	int l, lim;
	uint64_t bits;

	state[0] = 0x67452301;
	state[1] = 0xefcdab89;
	state[2] = 0x98badcfe;
	state[3] = 0x10325476;

	for (l = length; l >= 64; l -= 64) {
		encode_chunk(msg);
		msg += 16;
	}
	memcpy(buf, msg, l);
	buf[l++] = 128;
	lim = 56;
	if (l > lim) lim = 120;
	for (; l < lim; l++)
		buf[l] = 0;
	bits = (uint64_t)length << 3;
	memcpy(buf + l, &bits, sizeof(bits));
	encode_chunk((uint32_t *)buf);
	if (lim == 120)
		encode_chunk((uint32_t *)(buf + 64));
	memcpy(digest, state, 16);
}
