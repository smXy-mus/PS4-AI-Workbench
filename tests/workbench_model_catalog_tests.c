#include "workbench_model_catalog.h"
#include <assert.h>
#include <string.h>
int main(void){
 const WbModelCatalogEntry*q=wb_model_catalog_find("qwen3-4b-instruct-2507");
 const WbModelCatalogEntry*d=wb_model_catalog_find("deepseek-coder-6.7b-instruct");
 assert(wb_model_catalog_count()==2u);assert(wb_model_catalog_get(2u)==NULL);
 assert(wb_model_catalog_get(0u)==q);assert(wb_model_catalog_find(NULL)==NULL);
 assert(wb_model_catalog_find("")==NULL);assert(wb_model_catalog_find("missing")==NULL);
 assert(q&&d);assert(strcmp(q->quantization,"Q4_K_M")==0);
 assert(q->approximate_file_bytes==UINT64_C(2497278784));
 assert(strcmp(q->sha256,"e0cf720a7bf6e7c1d48e47a8c09021787f2714c4e9a28bea9b4160d824976046")==0);
 assert(strstr(q->download_url,"/resolve/f2bcc9ea86abdd9e576d83e1c9e350ce7c893ebc/")!=NULL);
 assert(q->default_context_tokens==4096u);assert((q->kind&WB_MODEL_KIND_GENERAL)!=0u);
 assert((q->kind&WB_MODEL_KIND_CODING)!=0u);
 assert(d->approximate_file_bytes==UINT64_C(4082888000));
 assert(strcmp(d->sha256,"0ed96b7f16d0d35b1771473d75586c50ab4359d9a3c905366ae613912c89d890")==0);
 assert(strstr(d->download_url,"/resolve/a10eb4449281f900bac2ef11e5f12f5f15c2fe04/")!=NULL);
 assert(d->default_context_tokens==4096u);assert(d->kind==WB_MODEL_KIND_CODING);
 return 0;
}
