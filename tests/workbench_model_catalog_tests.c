#include "workbench_model_catalog.h"

#include <assert.h>
#include <string.h>

int main(void) {
    const WbModelCatalogEntry *qwen;
    const WbModelCatalogEntry *deepseek;

    assert(wb_model_catalog_count() == 2u);
    assert(wb_model_catalog_get(2u) == NULL);
    assert(wb_model_catalog_get(0u) == wb_model_catalog_find("qwen3-4b-instruct-2507"));
    assert(wb_model_catalog_find(NULL) == NULL);
    assert(wb_model_catalog_find("") == NULL);
    assert(wb_model_catalog_find("missing") == NULL);

    qwen = wb_model_catalog_find("qwen3-4b-instruct-2507");
    assert(qwen != NULL);
    assert(strcmp(qwen->quantization, "Q4_K_M") == 0);
    assert(qwen->default_context_tokens == 4096u);
    assert((qwen->kind & WB_MODEL_KIND_GENERAL) != 0u);
    assert((qwen->kind & WB_MODEL_KIND_CODING) != 0u);

    deepseek = wb_model_catalog_find("deepseek-coder-6.7b-instruct");
    assert(deepseek != NULL);
    assert(deepseek->approximate_file_bytes > qwen->approximate_file_bytes);
    assert(deepseek->default_context_tokens == 4096u);
    assert(deepseek->kind == WB_MODEL_KIND_CODING);

    return 0;
}
