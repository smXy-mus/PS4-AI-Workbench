#include "workbench_model_catalog.h"
#include <string.h>
static const WbModelCatalogEntry k_models[] = {
 {"qwen3-4b-instruct-2507","Qwen3-4B-Instruct-2507","a-ivanovitch/Qwen3-4B-Instruct-2507-GGUF",
  "Qwen3-4B-Instruct-2507-Q4_K_M.gguf","Q4_K_M",
  "https://huggingface.co/a-ivanovitch/Qwen3-4B-Instruct-2507-GGUF/resolve/f2bcc9ea86abdd9e576d83e1c9e350ce7c893ebc/Qwen3-4B-Instruct-2507-Q4_K_M.gguf",
  "e0cf720a7bf6e7c1d48e47a8c09021787f2714c4e9a28bea9b4160d824976046",
  UINT64_C(2497278784),4096u,WB_MODEL_KIND_GENERAL|WB_MODEL_KIND_CODING},
 {"deepseek-coder-6.7b-instruct","DeepSeek-Coder-6.7B-Instruct","tensorblock/deepseek-coder-6.7b-instruct-GGUF",
  "deepseek-coder-6.7b-instruct-Q4_K_M.gguf","Q4_K_M",
  "https://huggingface.co/tensorblock/deepseek-coder-6.7b-instruct-GGUF/resolve/a10eb4449281f900bac2ef11e5f12f5f15c2fe04/deepseek-coder-6.7b-instruct-Q4_K_M.gguf",
  "0ed96b7f16d0d35b1771473d75586c50ab4359d9a3c905366ae613912c89d890",
  UINT64_C(4082888000),4096u,WB_MODEL_KIND_CODING}
};
size_t wb_model_catalog_count(void){return sizeof(k_models)/sizeof(k_models[0]);}
const WbModelCatalogEntry *wb_model_catalog_get(size_t i){return i<wb_model_catalog_count()?&k_models[i]:NULL;}
const WbModelCatalogEntry *wb_model_catalog_find(const char *id){size_t i;if(!id||!id[0])return NULL;for(i=0;i<wb_model_catalog_count();++i)if(strcmp(k_models[i].id,id)==0)return &k_models[i];return NULL;}
