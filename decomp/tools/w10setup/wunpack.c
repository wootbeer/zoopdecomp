/* Standalone unpacker for WATCOM install packs (wpack 1.1), after
   Open Watcom bld/wpack/c/decode.c. Usage: wunpack outdir pack [pack2 ...]
   Several packs are joined into one stream (split archives). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "wqsort.h"

#define STRBUF_SIZE 4096
#define LAHEAD_SIZE 60
#define THRESHOLD   2
#define NUM_CHARS   (256 - THRESHOLD + LAHEAD_SIZE)
#define MAX_CODE_BITS 16

static unsigned char *in; static size_t inlen, pos;
static unsigned char *out; static size_t outpos;
static unsigned char text_buf[STRBUF_SIZE + LAHEAD_SIZE - 1];
static unsigned char len[NUM_CHARS];
static int indicies[NUM_CHARS];
static unsigned short MinCodeLen, MinVal[MAX_CODE_BITS+1], MapOffset[MAX_CODE_BITS+1], CharMap[NUM_CHARS];
static unsigned short getbuf; static unsigned char getlen, secondbuf;
static const unsigned char Mask[] = {0,1,3,7,0xF,0x1F,0x3F,0x7F,0xFF};

static unsigned char rd(void) { return pos < inlen ? in[pos++] : 0; }
static void wr(unsigned char c) { out[outpos++] = c; }

static unsigned char d_code[256], d_len[256];
static void init_tables(void)
{
	/* same as the tables in decode.c */
	static const int groups[][3] = { /* count, code start, len */
		{32,0,3},{48,1,4},{64,4,5},{48,12,6},{48,24,7},{16,48,8} };
	int i = 0, g, k;
	for (g = 0; g < 6; g++) {
		int n = groups[g][0], per = 256, c = groups[g][1], l = groups[g][2];
		/* entries per code: 32 for len3, 16 len4, 8 len5, 4 len6, 2 len7, 1 len8 */
		per = 1 << (8 - l);
		for (k = 0; k < n; k++) { d_code[i] = (unsigned char)(c + k / per); d_len[i] = (unsigned char)l; i++; }
	}
}

static unsigned short GetByte(void)
{
	unsigned short i = getbuf >> 8;
	if (getlen >= 8) { getbuf <<= 8; getlen -= 8; }
	else { getbuf = secondbuf; i |= getbuf >> getlen; getbuf <<= (16 - getlen); secondbuf = rd(); }
	return i;
}

static int DecodePosition(void)
{
	unsigned short i, j, c;
	i = GetByte();
	c = (unsigned short)d_code[i] << 6;
	j = d_len[i];
	j -= 2;
	if (j > getlen) { getbuf |= (unsigned short)secondbuf << (8 - getlen); getlen += 8; secondbuf = rd(); }
	i = (i << j) | (getbuf >> (16 - j));
	getbuf <<= j; getlen -= j;
	return c | (i & 0x3f);
}

static int fill = ' ', sortmode;
static int cmpstable(const void *a, const void *b) { int l=*(const int*)a, r=*(const int*)b; if (len[l]!=len[r]) return len[l]-len[r]; return sortmode==1 ? l-r : r-l; }
static int CompLen(const int *l, const int *r) { return (int)len[*l] - (int)len[*r]; }

static void AssignCodes(int num)
{
	unsigned short codeinc = 0, lastlen = 0, codeval = 0, curroffset = 0;
	int index;
	if (getenv("WSORTCMD")) {
		/* the 1994 CLIB qsort orders equal lengths its own way: ask the helper */
		int z; FILE *f = fopen("wsort.in", "w");
		for (z = 0; z < num; z++) fprintf(f, "%d %d\n", indicies[z], len[indicies[z]]);
		fclose(f);
		f = popen(getenv("WSORTCMD"), "r");
		for (z = 0; z < num; z++) if (fscanf(f, "%d", &indicies[z]) != 1) { fprintf(stderr, "sort helper failed\n"); exit(1); }
		pclose(f);
	}
	else if (sortmode) qsort(indicies, num, sizeof(int), cmpstable);
	else wpack_qsort(indicies, num, sizeof(int), (int (*)(const void *, const void *))CompLen);
	for (index = 0; index <= MAX_CODE_BITS; index++) MinVal[index] = 0xFFFF;
	MinCodeLen = len[indicies[0]];
	for (index = num - 1; index >= 0; index--) {
		codeval += codeinc;
		if (len[indicies[index]] != lastlen) {
			lastlen = len[indicies[index]];
			codeinc = 1 << (16 - lastlen);
			MinVal[lastlen] = codeval;
			MapOffset[lastlen] = curroffset;
		}
		CharMap[curroffset++] = indicies[index];
	}
}

static void MakeShannonTrie(void)
{
	unsigned short numcoded, num = 0, curr = 0, entry;
	unsigned char entrylen, entrynum;
	numcoded = rd() + 1;
	while (numcoded > 0) {
		entry = rd();
		if (entry & 0x80) curr += (entry & 0x7F) + 1;
		else {
			entrynum = (entry >> 4) + 1; entrylen = (entry & 0xF) + 1;
			while (entrynum > 0) { indicies[num] = curr; len[curr] = entrylen; num++; curr++; entrynum--; }
		}
		numcoded--;
	}
	AssignCodes(num);
	if (getenv("WDUMP")) { int z; FILE *df = fopen(getenv("WDUMP"), "w"); for (z = 0; z < num; z++) fprintf(df, "%d\n", indicies[z]); fclose(df); }
}

static void NoShannonDecode(unsigned long textsize)
{
	int i, j, k, r, c; unsigned long count;
	if (!textsize) return;
	getlen = 0; getbuf = 0; secondbuf = rd();
	for (i = 0; i < STRBUF_SIZE - LAHEAD_SIZE; i++) text_buf[i] = fill;
	r = STRBUF_SIZE - LAHEAD_SIZE;
	for (count = 0; count < textsize;) {
		if (getlen == 0) { getbuf = ((unsigned short)secondbuf << 8) | rd(); getlen = 16; secondbuf = rd(); }
		else if (getlen <= 8) { getbuf |= (unsigned short)secondbuf << (8 - getlen); getlen += 8; secondbuf = rd(); }
		if ((short)getbuf < 0) {
			j = (getbuf >> 9) & 0x3F; getlen -= 7; getbuf <<= 7;
			i = (r - DecodePosition() - 1) & (STRBUF_SIZE - 1);
			for (k = 0; k < j; k++) { c = text_buf[(i + k) & (STRBUF_SIZE - 1)]; text_buf[r++] = c; wr(c); r &= STRBUF_SIZE - 1; }
			count += j;
		} else {
			c = getbuf >> 7; getbuf <<= 9; getlen -= 9;
			wr(c); text_buf[r++] = c; r &= STRBUF_SIZE - 1; count++;
		}
	}
}

static void DoDecode(unsigned long textsize)
{
	int i, j, k, r, c, spare, codelen; unsigned long count;
	if (!textsize) return;
	MakeShannonTrie();
	getlen = 0; getbuf = 0; secondbuf = rd();
	for (i = 0; i < STRBUF_SIZE - LAHEAD_SIZE; i++) text_buf[i] = fill;
	r = STRBUF_SIZE - LAHEAD_SIZE;
	for (count = 0; count < textsize;) {
		if (getlen < 8) { getbuf |= (unsigned short)secondbuf << (8 - getlen); getlen += 8; secondbuf = rd(); }
		spare = getlen - 8; getlen = 16;
		getbuf |= secondbuf >> spare;
		codelen = MinCodeLen;
		for (;;) { if (getbuf >= MinVal[codelen]) break; codelen++; }
		c = CharMap[MapOffset[codelen] + ((getbuf - MinVal[codelen]) >> (16 - codelen))];
		getbuf <<= codelen; getlen -= codelen;
		if (spare > codelen) getlen -= 8 - spare;
		else { getbuf |= (secondbuf & Mask[spare]) << (codelen - spare); getlen += spare; secondbuf = rd(); }
		if (c < 256) { wr(c); text_buf[r++] = c; r &= STRBUF_SIZE - 1; count++; }
		else {
			i = (r - DecodePosition() - 1) & (STRBUF_SIZE - 1);
			j = c - 255 + THRESHOLD;
			for (k = 0; k < j; k++) { c = text_buf[(i + k) & (STRBUF_SIZE - 1)]; text_buf[r++] = c; wr(c); r &= STRBUF_SIZE - 1; }
			count += j;
		}
	}
}

static uint32_t u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

int main(int argc, char **argv)
{
	int a, f, nfiles, infolen; uint32_t infooff; const unsigned char *ip;
	init_tables();
	if (getenv("WFILL")) fill = atoi(getenv("WFILL"));
	if (getenv("WSORT")) sortmode = atoi(getenv("WSORT"));
	for (a = 2; a < argc; a++) {
		FILE *fp = fopen(argv[a], "rb"); long n;
		if (!fp) { perror(argv[a]); return 1; }
		fseek(fp, 0, SEEK_END); n = ftell(fp); fseek(fp, 0, SEEK_SET);
		in = realloc(in, inlen + n); fread(in + inlen, 1, n, fp); inlen += n; fclose(fp);
	}
	if (inlen < 16 || in[0] != 0x03 || in[1] != 0x24) { fprintf(stderr, "not a wpack archive\n"); return 1; }
	nfiles = in[4] | in[5] << 8; infolen = in[6] | in[7] << 8; infooff = u32(in + 8);
	ip = in + infooff;
	for (f = 0; f < nfiles; f++) {
		uint32_t length = u32(ip), addr = u32(ip + 4);
		int nl = ip[16] & 0x7f, noshan = ip[16] & 0x80;
		char name[256], path[1024]; FILE *o;
		memcpy(name, ip + 17, nl); name[nl] = 0;
		out = malloc(length + 128); outpos = 0; pos = addr;
		if (noshan) NoShannonDecode(length); else DoDecode(length);
		snprintf(path, sizeof path, "%s/%s", argv[1], name);
		o = fopen(path, "wb"); if (!o) { perror(path); return 1; }
		fwrite(out, 1, length, o); fclose(o); free(out);
		printf("%s %u\n", name, length);
		ip += 17 + nl;
	}
	(void)infolen;
	return 0;
}
