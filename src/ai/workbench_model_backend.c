#include "workbench_model_backend.h"

#include <string.h>

static int ops_are_valid(const WbModelBackendOps *ops)
{
    return ops && ops->initialize && ops->get_model_info &&
           ops->begin_completion && ops->poll_completion &&
           ops->cancel_completion && ops->shutdown;
}

WbModelResult wb_model_backend_initialize(WbModelBackend *backend,
                                           const WbModelBackendOps *ops,
                                           void *context,
                                           const char *model_path,
                                           const char *runtime_options_json)
{
    if (!backend || !ops_are_valid(ops) || !model_path || !model_path[0])
        return WB_MODEL_INVALID_ARGUMENT;
    if (backend->initialized)
        return WB_MODEL_INVALID_STATE;

    if (ops->initialize(context, model_path, runtime_options_json) != 0)
        return WB_MODEL_BACKEND_ERROR;

    backend->ops = ops;
    backend->context = context;
    backend->initialized = 1;
    backend->completion_active = 0;
    return WB_MODEL_OK;
}

WbModelResult wb_model_backend_get_info(WbModelBackend *backend,
                                         WbModelInfo *info)
{
    if (!backend || !info)
        return WB_MODEL_INVALID_ARGUMENT;
    if (!backend->initialized || backend->completion_active)
        return WB_MODEL_INVALID_STATE;
    memset(info, 0, sizeof(*info));
    if (backend->ops->get_model_info(backend->context, info) != 0)
        return WB_MODEL_BACKEND_ERROR;
    info->backend_name[WB_MODEL_BACKEND_NAME_MAX - 1] = '\0';
    info->model_name[WB_MODEL_INFO_NAME_MAX - 1] = '\0';
    info->model_revision[WB_MODEL_INFO_REVISION_MAX - 1] = '\0';
    return WB_MODEL_OK;
}

WbModelResult wb_model_backend_begin(WbModelBackend *backend,
                                      const WbModelCompletionRequest *request)
{
    if (!backend || !request || !request->messages_json ||
        !request->messages_json[0] || request->max_tokens == 0)
        return WB_MODEL_INVALID_ARGUMENT;
    if (!backend->initialized || backend->completion_active)
        return WB_MODEL_INVALID_STATE;
    if (backend->ops->begin_completion(backend->context, request) != 0)
        return WB_MODEL_BACKEND_ERROR;
    backend->completion_active = 1;
    return WB_MODEL_OK;
}

WbModelResult wb_model_backend_poll(WbModelBackend *backend, char *output,
                                     size_t output_capacity,
                                     WbModelPollState *state)
{
    if (!backend || !output || output_capacity == 0 || !state)
        return WB_MODEL_INVALID_ARGUMENT;
    if (!backend->initialized || !backend->completion_active)
        return WB_MODEL_INVALID_STATE;

    output[0] = '\0';
    *state = WB_MODEL_POLL_FAILED;
    if (backend->ops->poll_completion(backend->context, output,
                                      output_capacity, state) != 0) {
        (void)backend->ops->cancel_completion(backend->context);
        backend->completion_active = 0;
        output[0] = '\0';
        return WB_MODEL_BACKEND_ERROR;
    }
    output[output_capacity - 1] = '\0';
    if (*state != WB_MODEL_POLL_PENDING &&
        *state != WB_MODEL_POLL_COMPLETE && *state != WB_MODEL_POLL_FAILED) {
        (void)backend->ops->cancel_completion(backend->context);
        backend->completion_active = 0;
        output[0] = '\0';
        return WB_MODEL_BACKEND_ERROR;
    }
    if (*state == WB_MODEL_POLL_COMPLETE || *state == WB_MODEL_POLL_FAILED)
        backend->completion_active = 0;
    return WB_MODEL_OK;
}

WbModelResult wb_model_backend_cancel(WbModelBackend *backend)
{
    if (!backend)
        return WB_MODEL_INVALID_ARGUMENT;
    if (!backend->initialized || !backend->completion_active)
        return WB_MODEL_INVALID_STATE;
    if (backend->ops->cancel_completion(backend->context) != 0)
        return WB_MODEL_BACKEND_ERROR;
    backend->completion_active = 0;
    return WB_MODEL_OK;
}

void wb_model_backend_shutdown(WbModelBackend *backend)
{
    if (!backend || !backend->initialized)
        return;
    if (backend->completion_active) {
        (void)backend->ops->cancel_completion(backend->context);
        backend->completion_active = 0;
    }
    backend->ops->shutdown(backend->context);
    backend->ops = NULL;
    backend->context = NULL;
    backend->initialized = 0;
}
