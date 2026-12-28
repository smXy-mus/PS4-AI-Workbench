#ifndef WB_TEST_ORBIS_KEYBOARD_H
#define WB_TEST_ORBIS_KEYBOARD_H
#include <stdint.h>
#define ORBIS_KEYBOARD_MOD_LEFT_CTRL 1
#define ORBIS_KEYBOARD_MOD_RIGHT_CTRL 16
#define ORBIS_KEYBOARD_KEY_RETURN 40
#define ORBIS_KEYBOARD_KEY_ESCAPE 41
typedef struct {
    uint32_t timestamp;
    uint8_t padding[12];
    int32_t unk1;
    int32_t nkeys;
    uint32_t locks;
    uint32_t mods;
    uint16_t keycodes[32];
} OrbisKeyboardData;
int32_t sceKeyboardInit(void);
int32_t sceKeyboardOpen(int32_t user_id, int32_t type, int32_t index, void *param);
int32_t sceKeyboardReadState(int32_t handle, OrbisKeyboardData *data);
#endif
