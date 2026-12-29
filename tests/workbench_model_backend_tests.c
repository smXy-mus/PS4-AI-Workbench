#include "workbench_model_backend.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int initialized;
    int active;
    int shutdowns;
    int cancels;
    int polls;
    int invalid_poll_state;
    int poll_error;
    int unterminated_info;
    int unterminated_output;
    int initialize_error;
    int info_error;
    int begin_error;
    int cancel_error;
} FakeModel;

static int fake_initialize(void *ctx, const char *path, const char *options)
{
    FakeModel *m = (FakeModel *)ctx;
    assert(path && strcmp(path, "/models/fake.gguf") == 0);
    (void)options;
    m->initialized++;
    return m->initialize_error ? -1 : 0;
}

static int fake_info(void *ctx, WbModelInfo *info)
{
    FakeModel *m = (FakeModel *)ctx;
    if (m->info_error) return -1;
    if (m->unterminated_info) {
        memset(info->backend_name, 'B', sizeof(info->backend_name));
        memset(info->model_name, 'M', sizeof(info->model_name));
        memset(info->model_revision, 'R', sizeof(info->model_revision));
    } else {
        strcpy(info->backend_name, "fake");
        strcpy(info->model_name, "test-model");
    }
    info->context_tokens = 2048;
    info->capabilities = WB_MODEL_CAP_CHAT | WB_MODEL_CAP_CANCELLATION;
    return 0;
}

static int fake_begin(void *ctx, const WbModelCompletionRequest *request)
{
    FakeModel *m = (FakeModel *)ctx;
    assert(request->max_tokens == 32);
    if (m->begin_error) return -1;
    m->active = 1;
    return 0;
}

static int fake_poll(void *ctx, char *out, size_t cap, WbModelPollState *state)
{
    FakeModel *m = (FakeModel *)ctx;
    assert(m->active);
    if (m->poll_error) {
        m->poll_error = 0;
        return -1;
    }
    if (m->unterminated_output) {
        memset(out, 'X', cap);
        *state = WB_MODEL_POLL_COMPLETE;
        m->active = 0;
        m->unterminated_output = 0;
        return 0;
    }
    if (m->invalid_poll_state) {
        m->invalid_poll_state = 0;
        strcpy(out, "bad");
        *state = (WbModelPollState)99;
        return 0;
    }
    if (m->polls++ == 0) {
        if (cap < 4) return -1;
        strcpy(out, "hel");
        *state = WB_MODEL_POLL_PENDING;
    } else {
        if (cap < 3) return -1;
        strcpy(out, "lo");
        *state = WB_MODEL_POLL_COMPLETE;
        m->active = 0;
    }
    return 0;
}

static int fake_cancel(void *ctx)
{
    FakeModel *m = (FakeModel *)ctx;
    m->cancels++;
    if (m->cancel_error) return -1;
    m->active = 0;
    return 0;
}

static void fake_shutdown(void *ctx)
{
    FakeModel *m = (FakeModel *)ctx;
    m->shutdowns++;
}

int main(void)
{
    static const WbModelBackendOps ops = {
        fake_initialize, fake_info, fake_begin, fake_poll,
        fake_cancel, fake_shutdown
    };
    FakeModel fake = {0};
    WbModelBackend backend = {0};
    WbModelInfo info;
    WbModelCompletionRequest request = {"[{\"role\":\"user\",\"content\":\"hi\"}]", NULL, 32};
    WbModelPollState state;
    char output[16];

    assert(wb_model_backend_get_info(&backend, &info) == WB_MODEL_INVALID_STATE);
    fake.initialize_error = 1;
    assert(wb_model_backend_initialize(&backend, &ops, &fake,
                                       "/models/fake.gguf", "{}") == WB_MODEL_BACKEND_ERROR);
    assert(backend.initialized == 0 && backend.ops == NULL);
    fake.initialize_error = 0;
    assert(wb_model_backend_initialize(&backend, &ops, &fake,
                                       "/models/fake.gguf", "{}") == WB_MODEL_OK);
    assert(wb_model_backend_initialize(&backend, &ops, &fake,
                                       "/models/fake.gguf", "{}") == WB_MODEL_INVALID_STATE);
    assert(wb_model_backend_get_info(&backend, &info) == WB_MODEL_OK);
    assert(strcmp(info.backend_name, "fake") == 0);
    assert(info.context_tokens == 2048);

    fake.info_error = 1;
    assert(wb_model_backend_get_info(&backend, &info) == WB_MODEL_BACKEND_ERROR);
    fake.info_error = 0;

    fake.unterminated_info = 1;
    assert(wb_model_backend_get_info(&backend, &info) == WB_MODEL_OK);
    assert(info.backend_name[WB_MODEL_BACKEND_NAME_MAX - 1] == '\0');
    assert(info.model_name[WB_MODEL_INFO_NAME_MAX - 1] == '\0');
    assert(info.model_revision[WB_MODEL_INFO_REVISION_MAX - 1] == '\0');
    fake.unterminated_info = 0;

    fake.begin_error = 1;
    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_BACKEND_ERROR);
    assert(backend.completion_active == 0);
    fake.begin_error = 0;
    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_OK);
    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_INVALID_STATE);
    assert(wb_model_backend_poll(&backend, output, sizeof(output), &state) == WB_MODEL_OK);
    assert(state == WB_MODEL_POLL_PENDING && strcmp(output, "hel") == 0);
    assert(wb_model_backend_poll(&backend, output, sizeof(output), &state) == WB_MODEL_OK);
    assert(state == WB_MODEL_POLL_COMPLETE && strcmp(output, "lo") == 0);
    assert(wb_model_backend_poll(&backend, output, sizeof(output), &state) == WB_MODEL_INVALID_STATE);

    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_OK);
    fake.unterminated_output = 1;
    assert(wb_model_backend_poll(&backend, output, sizeof(output), &state) == WB_MODEL_OK);
    assert(state == WB_MODEL_POLL_COMPLETE);
    assert(output[sizeof(output) - 1] == '\0');
    assert(strlen(output) == sizeof(output) - 1);

    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_OK);
    fake.cancel_error = 1;
    assert(wb_model_backend_cancel(&backend) == WB_MODEL_BACKEND_ERROR);
    assert(backend.completion_active == 1);
    fake.cancel_error = 0;
    assert(wb_model_backend_cancel(&backend) == WB_MODEL_OK);
    assert(fake.cancels == 2);

    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_OK);
    fake.invalid_poll_state = 1;
    assert(wb_model_backend_poll(&backend, output, sizeof(output), &state) == WB_MODEL_BACKEND_ERROR);
    assert(fake.cancels == 3 && backend.completion_active == 0);

    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_OK);
    fake.poll_error = 1;
    assert(wb_model_backend_poll(&backend, output, sizeof(output), &state) == WB_MODEL_BACKEND_ERROR);
    assert(fake.cancels == 4 && backend.completion_active == 0);

    assert(wb_model_backend_begin(&backend, &request) == WB_MODEL_OK);
    wb_model_backend_shutdown(&backend);
    assert(fake.cancels == 5);
    assert(fake.shutdowns == 1);
    assert(backend.initialized == 0 && backend.ops == NULL);

    puts("workbench_model_backend_tests: OK");
    return 0;
}
