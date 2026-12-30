#include "workbench_sha256.h"
#include <stdio.h>
#include <string.h>
int main(void){WbSha256 c;uint8_t d[32];char h[65];wb_sha256_init(&c);wb_sha256_update(&c,"abc",3);wb_sha256_final(&c,d);wb_sha256_hex(d,h);if(strcmp(h,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")){fprintf(stderr,"SHA-256 mismatch: %s\n",h);return 1;}puts("SHA-256 known-answer test passed");return 0;}
