#include "workbench_sha256.h"
#include <stdio.h>
#include <string.h>
int main(void) {
    WbSha256 c; uint8_t d[32]; char hex[65];
    wb_sha256_init(&c); wb_sha256_update(&c,"abc",3); wb_sha256_final(&c,d); wb_sha256_hex(d,hex);
    if(strcmp(hex,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")!=0){fprintf(stderr,"SHA-256 mismatch: %s\\n",hex);return 1;}
    puts("SHA-256 known-answer test passed"); return 0;
}
