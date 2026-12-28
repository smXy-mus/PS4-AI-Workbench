#ifndef WB_TEST_ORBIS_LIBKERNEL_H
#define WB_TEST_ORBIS_LIBKERNEL_H
#include <stddef.h>
#include <stdint.h>
const char *sceKernelGetFsSandboxRandomWord(void);
uint32_t sceKernelLoadStartModule(const char *, size_t, const void *, uint32_t, void *, void *);
int32_t sceKernelDlsym(int32_t, const char *, void **);
#endif
