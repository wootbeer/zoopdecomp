/* Render XMI files to a WAV with the port's AIL, to check the music and sound effects.
 * build: gcc -O2 -Isrc/sys tools/xmi2wav.c src/sys/ail.c src/sys/opl3.c -lm -o xmi2wav
 * usage: xmi2wav GAMEFOLDER out.wav SECONDS SFX/TUN1.XMI [more XMI files played together]
 */
#include "ail.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static const char *dir;
void plat_audio_lock(void) {}
void plat_audio_unlock(void) {}
void *plat_load_file(const char *name, long *size) {
	char p[512]; FILE *f; void *b; snprintf(p, sizeof p, "%s/%s", dir, name);
	f = fopen(p, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); *size = ftell(f); fseek(f, 0, SEEK_SET);
	b = *size > 0 ? malloc(*size) : NULL;
	if (b && fread(b, 1, *size, f) != (size_t)*size) { free(b); b = NULL; }
	fclose(f); return b; }
int main(int argc, char **argv) {
	HMDIDRIVER mdi; HDIGDRIVER dig; long n, wn; void *wvl; FILE *o; int i, secs;
	if (argc < 5) { fprintf(stderr, "usage: xmi2wav GAMEFOLDER out.wav SECONDS FILE.XMI...\n"); return 1; }
	dir = argv[1]; secs = atoi(argv[3]);
	AIL_startup(); AIL_install_MDI_INI(&mdi); AIL_install_DIG_INI(&dig);
	wvl = plat_load_file("SFX/ZOOP.WVL", &wn);
	AIL_create_wave_synthesizer(dig, mdi, wvl, 8);
	o = fopen(argv[2], "wb");
	if (!o) { perror(argv[2]); return 1; }
	{ unsigned char h[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0, 0x44,0xac,0,0, 0x10,0xb1,2,0, 4,0,16,0,'d','a','t','a'}; fwrite(h, 1, 44, o); }
	long tot = 0; double peak = 0, sum = 0;
	for (i = 4; i < argc; i++) {
		void *x = plat_load_file(argv[i], &n);
		HSEQUENCE s = AIL_allocate_sequence_handle(mdi);
		if (!x || !AIL_init_sequence(s, x, 0)) { printf("init failed %s\n", argv[i]); return 1; }
		AIL_start_sequence(s);
	}
	static int16_t buf[2 * 441];
	for (i = 0; i < secs * 100; i++) {
		int k; AIL_port_render(buf, 441); fwrite(buf, 2, 882, o); tot += 882 * 2;
		for (k = 0; k < 882; k++) { double v = abs(buf[k]); if (v > peak) peak = v; sum += v; }
	}
	fseek(o, 4, SEEK_SET); { int r = tot + 36; fwrite(&r, 4, 1, o); } fseek(o, 40, SEEK_SET); fwrite(&tot, 4, 1, o); fclose(o);
	printf("%s: peak %.0f mean %.0f\n", argv[2], peak, sum / (secs * 100 * 882));
	return 0; }
