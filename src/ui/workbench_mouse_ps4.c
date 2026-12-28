#include "workbench_input_ps4.h"

#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* OpenOrbis declares the Mouse exports without prototypes. Resolve the verified
 * exports at runtime so a missing mouse module never prevents DS4 startup. */
typedef struct {
    uint64_t timestamp;
    uint8_t connected;
    uint8_t padding[3];
    uint32_t buttons;
    int32_t x, y, wheel, tilt;
    uint8_t reserve[8];
} WbOrbisMouseData;

typedef struct {
    uint8_t flag;
    uint8_t reserve[7];
} WbOrbisMouseOpenParam;

typedef int32_t (*WbMouseInitFn)(void);
typedef int32_t (*WbMouseOpenFn)(int32_t, int32_t, int32_t, WbOrbisMouseOpenParam *);
typedef int32_t (*WbMouseReadFn)(int32_t, WbOrbisMouseData *, int32_t);

static int mouse_attempted;
static int mouse_handle = -1;
static WbMouseReadFn mouse_read_fn;
static uint32_t previous_buttons;
static unsigned mouse_retry_polls;

static int load_mouse_library(void) {
    const char *word;
    char path[160];
    int32_t module = -1;
    static const char *const dirs[] = { "common/lib", "priv/lib" };
    if (sceSysmoduleLoadModule(ORBIS_SYSMODULE_MOUSE) != 0) {
        /* The system module may already be loaded; still try resolving its SPRX. */
    }
    word = sceKernelGetFsSandboxRandomWord();
    if (!word || !word[0]) return -1;

    for (unsigned i = 0; i < sizeof(dirs) / sizeof(dirs[0]); ++i) {
        void *unused = NULL;
        (void)unused;
        if (snprintf(path, sizeof(path), "/%s/%s/libSceMouse.sprx", word, dirs[i]) >= (int)sizeof(path))
            continue;
        module = (int32_t)sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
        if (module >= 0) break;
    }
    if (module < 0)
        module = (int32_t)sceKernelLoadStartModule("/system/common/lib/libSceMouse.sprx", 0, NULL, 0, NULL, NULL);
    return module;
}

static void mouse_start(void) {
    int32_t user_id = -1;
    int32_t module;
    void *address = NULL;
    WbMouseInitFn init_fn = NULL;
    WbMouseOpenFn open_fn = NULL;
    WbOrbisMouseOpenParam param = {1, {0}};

    if (mouse_attempted) return;
    mouse_attempted = 1;

    module = load_mouse_library();
    if (module < 0) return;

    if (sceKernelDlsym(module, "sceMouseInit", &address) != 0 || !address) return;
    memcpy(&init_fn, &address, sizeof(init_fn));
    address = NULL;
    if (sceKernelDlsym(module, "sceMouseOpen", &address) != 0 || !address) return;
    memcpy(&open_fn, &address, sizeof(open_fn));
    address = NULL;
    if (sceKernelDlsym(module, "sceMouseRead", &address) != 0 || !address) return;
    memcpy(&mouse_read_fn, &address, sizeof(mouse_read_fn));

    if (sceUserServiceGetInitialUser(&user_id) != 0 || user_id < 0) return;
    if (init_fn() < 0) return;
    mouse_handle = open_fn(user_id, 0, 0, &param);
    if (mouse_handle < 0) mouse_read_fn = NULL;
}

int wb_ps4_mouse_poll(WbMouseState *state) {
    WbOrbisMouseData samples[16];
    int32_t count;
    if (!state) return 0;
    memset(state, 0, sizeof(*state));
    if (mouse_handle < 0 || !mouse_read_fn) {
        if (!mouse_attempted || ++mouse_retry_polls >= 120) {
            mouse_attempted = 0;
            mouse_retry_polls = 0;
            mouse_start();
        }
    }
    if (mouse_handle < 0 || !mouse_read_fn) return 0;

    memset(samples, 0, sizeof(samples));
    count = mouse_read_fn(mouse_handle, samples, 16);
    if (count < 0) return 0;
    if (count > 16) count = 16;

    state->available = 1;
    for (int32_t i = 0; i < count; ++i) {
        uint32_t now;
        if (!samples[i].connected) {
            previous_buttons = 0;
            continue;
        }
        state->dx += samples[i].x;
        state->dy += samples[i].y;
        state->wheel += samples[i].wheel;
        now = samples[i].buttons & 7u;
        state->pressed |= now & ~previous_buttons;
        previous_buttons = now;
        state->held = now;
    }
    return 1;
}
