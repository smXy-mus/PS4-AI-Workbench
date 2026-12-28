#ifndef WB_TEST_ORBIS_SYSMODULE_H
#include <stdint.h>
#define WB_TEST_ORBIS_SYSMODULE_H
enum OrbisSysModule { ORBIS_SYSMODULE_MOUSE = 0x00A9, ORBIS_SYSMODULE_KEYBOARD = 0x0106 };
int32_t sceSysmoduleLoadModule(enum OrbisSysModule module_id);
#endif
