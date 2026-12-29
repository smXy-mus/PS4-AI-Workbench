#ifndef WORKBENCH_MODEL_CATALOG_H
#define WORKBENCH_MODEL_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WB_MODEL_ID_MAX 40
#define WB_MODEL_CATALOG_NAME_MAX 96
#define WB_MODEL_SOURCE_MAX 128
#define WB_MODEL_FILENAME_MAX 112
#define WB_MODEL_QUANT_MAX 16

typedef enum {
    WB_MODEL_KIND_GENERAL = 1,
    WB_MODEL_KIND_CODING = 2
} WbModelKind;

typedef struct {
    const char *id;
    const char *display_name;
    const char *source_repository;
    const char *filename;
    const char *quantization;
    uint64_t approximate_file_bytes;
    unsigned default_context_tokens;
    unsigned kind;
} WbModelCatalogEntry;

/* Returns the number of built-in model profiles. Entries are immutable and
 * remain valid for the lifetime of the process. Model weights are never
 * embedded in the application or fetched automatically. */
size_t wb_model_catalog_count(void);
const WbModelCatalogEntry *wb_model_catalog_get(size_t index);
const WbModelCatalogEntry *wb_model_catalog_find(const char *id);

#ifdef __cplusplus
}
#endif

#endif
