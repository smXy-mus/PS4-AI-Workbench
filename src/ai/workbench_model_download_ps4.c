#define _XOPEN_SOURCE 700
#include "workbench_model_download_ps4.h"
#include "workbench_model_catalog.h"
#include "workbench_sha256.h"
#include <stdbool.h>
#include <orbis/Net.h>
#include <orbis/Sysmodule.h>
#include "curl/curl.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>

#define WB_MODEL_DIR "/data/ai-workbench/models"
#define WB_HTTP_AGENT "PS4-AI-Workbench/0.3"
#define WB_DOWNLOAD_CHUNK (64u*1024u)
#define WB_NET_POOL_SIZE (1024u*1024u)
#define WB_CA_BUNDLE_PATH "/app0/assets/cacert.pem"

static int g_last_http_errno;
static int g_net_pool=-1;
static char g_last_http_host[256];
static pthread_mutex_t g_cancel_lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_curl_lock=PTHREAD_MUTEX_INITIALIZER;
static int g_cancel_requested;
static int g_curl_initialized;
static int g_net_initialized;

static int download_cancelled(void){
 int value;
 pthread_mutex_lock(&g_cancel_lock);
 value=g_cancel_requested;
 pthread_mutex_unlock(&g_cancel_lock);
 return value;
}
void wb_model_download_cancel(void){
 pthread_mutex_lock(&g_cancel_lock);
 g_cancel_requested=1;
 pthread_mutex_unlock(&g_cancel_lock);
}
void wb_model_download_clear_cancel(void){
 pthread_mutex_lock(&g_cancel_lock);
 g_cancel_requested=0;
 pthread_mutex_unlock(&g_cancel_lock);
}
static int http_initialize(void){
 CURLcode rc;
 if(!g_net_initialized){
  if(sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET)<0)return -1;
  if(sceNetInit()<0)return -1;
  g_net_pool=sceNetPoolCreate("wbModelNet",WB_NET_POOL_SIZE,0);
  if(g_net_pool<0)return -1;
  g_net_initialized=1;
 }
 pthread_mutex_lock(&g_curl_lock);
 if(!g_curl_initialized){
  rc=curl_global_init(CURL_GLOBAL_DEFAULT);
  if(rc!=CURLE_OK){pthread_mutex_unlock(&g_curl_lock);g_last_http_errno=(int)rc;return -2;}
  g_curl_initialized=1;
 }
 pthread_mutex_unlock(&g_curl_lock);
 return 0;
}
static int safe_filename(const char*n){
 const char*p;
 if(!n||!*n||strstr(n,"..")||strchr(n,'/')||strchr(n,'\\')||strlen(n)>120)return 0;
 for(p=n;*p;++p)if((unsigned char)*p<32)return 0;
 return 1;
}
static void url_host(const char *url,char *out,size_t cap){
 const char *p,*end;size_t n;
 if(!out||cap==0)return;
 out[0]='\0';
 if(!url)return;
 p=strstr(url,"://");p=p?p+3:url;end=p;
 while(*end&&*end!='/'&&*end!='?'&&*end!='#'&&*end!=':')++end;
 n=(size_t)(end-p);if(n>=cap)n=cap-1u;
 memcpy(out,p,n);out[n]='\0';
}
static int verify_file(const char*path,uint64_t expected_size,const char*expected_sha){
 FILE*f=fopen(path,"rb");uint8_t *buf=NULL,magic[4],digest[32];char hex[65];size_t n;uint64_t total=0;WbSha256 c;int result=0;
 if(!f)return -1;
 if(fread(magic,1,4,f)!=4||memcmp(magic,"GGUF",4)!=0){fclose(f);return -2;}
 if(fseek(f,0,SEEK_SET)!=0){fclose(f);return -1;}
 buf=(uint8_t*)malloc(65536u);if(!buf){fclose(f);return -1;}
 wb_sha256_init(&c);
 while((n=fread(buf,1,65536u,f))>0){wb_sha256_update(&c,buf,n);total+=(uint64_t)n;}
 if(ferror(f))result=-1;
 free(buf);fclose(f);
 if(result)return result;
 if(expected_size&&total!=expected_size)return -3;
 wb_sha256_final(&c,digest);wb_sha256_hex(digest,hex);
 return expected_sha&&strcmp(hex,expected_sha)!=0?-4:0;
}
typedef struct WbCurlTransfer {
 FILE *file;
 uint64_t base;
 uint64_t written;
 uint64_t expected;
 WbModelDownloadProgress progress;
 void *user;
} WbCurlTransfer;
static size_t curl_write_data(char *ptr,size_t size,size_t nmemb,void *userdata){
 WbCurlTransfer *t=(WbCurlTransfer*)userdata;
 size_t bytes;
 if(!t||!t->file||size==0||nmemb>SIZE_MAX/size)return 0;
 if(download_cancelled())return 0;
 bytes=size*nmemb;
 if(t->expected&&t->base+t->written+(uint64_t)bytes>t->expected)return 0;
 if(fwrite(ptr,1,bytes,t->file)!=bytes)return 0;
 t->written+=(uint64_t)bytes;
 if(t->progress)t->progress(t->base+t->written,t->expected,t->user);
 return bytes;
}
static int curl_progress(void *userdata,curl_off_t dltotal,curl_off_t dlnow,curl_off_t ultotal,curl_off_t ulnow){
 WbCurlTransfer *t=(WbCurlTransfer*)userdata;
 (void)dltotal;(void)dlnow;(void)ultotal;(void)ulnow;
 return download_cancelled()?1:0;
}
static CURLcode configure_curl(CURL *curl,const char *url,WbCurlTransfer *transfer,uint64_t resume){
 CURLcode rc;
#define WB_SETOPT(opt,val) do{rc=curl_easy_setopt(curl,(opt),(val));if(rc!=CURLE_OK)return rc;}while(0)
 WB_SETOPT(CURLOPT_URL,url);
 WB_SETOPT(CURLOPT_USERAGENT,WB_HTTP_AGENT);
 WB_SETOPT(CURLOPT_HTTP_VERSION,(long)CURL_HTTP_VERSION_1_1);
 WB_SETOPT(CURLOPT_FOLLOWLOCATION,1L);
 WB_SETOPT(CURLOPT_MAXREDIRS,8L);
 WB_SETOPT(CURLOPT_PROTOCOLS_STR,"https");
 WB_SETOPT(CURLOPT_REDIR_PROTOCOLS_STR,"https");
 WB_SETOPT(CURLOPT_SSL_VERIFYPEER,1L);
 WB_SETOPT(CURLOPT_SSL_VERIFYHOST,2L);
 WB_SETOPT(CURLOPT_CAINFO,WB_CA_BUNDLE_PATH);
 WB_SETOPT(CURLOPT_NOSIGNAL,1L);
 WB_SETOPT(CURLOPT_CONNECTTIMEOUT,30L);
 WB_SETOPT(CURLOPT_LOW_SPEED_LIMIT,1L);
 WB_SETOPT(CURLOPT_LOW_SPEED_TIME,180L);
 WB_SETOPT(CURLOPT_TCP_KEEPALIVE,1L);
 WB_SETOPT(CURLOPT_BUFFERSIZE,(long)WB_DOWNLOAD_CHUNK);
 WB_SETOPT(CURLOPT_FAILONERROR,0L);
 WB_SETOPT(CURLOPT_WRITEFUNCTION,curl_write_data);
 WB_SETOPT(CURLOPT_WRITEDATA,transfer);
 WB_SETOPT(CURLOPT_XFERINFOFUNCTION,curl_progress);
 WB_SETOPT(CURLOPT_XFERINFODATA,transfer);
 WB_SETOPT(CURLOPT_NOPROGRESS,0L);
 if(resume){char range[64];snprintf(range,sizeof(range),"%llu-",(unsigned long long)resume);WB_SETOPT(CURLOPT_RANGE,range);}
#undef WB_SETOPT
 return CURLE_OK;
}
static int perform_transfer(const char *url,FILE *fp,uint64_t base,uint64_t expected,
 WbModelDownloadProgress progress,void *user,uint64_t resume,long *http_status,uint64_t *written){
 CURL *curl;CURLcode rc;char *effective=NULL;WbCurlTransfer transfer;
 memset(&transfer,0,sizeof(transfer));
 transfer.file=fp;transfer.base=base;transfer.expected=resume?0:expected;
 transfer.progress=progress;transfer.user=user;
 curl=curl_easy_init();if(!curl)return -6;
 rc=configure_curl(curl,url,&transfer,resume);
 if(rc==CURLE_OK)rc=curl_easy_perform(curl);
 (void)curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,http_status);
 if(curl_easy_getinfo(curl,CURLINFO_EFFECTIVE_URL,&effective)==CURLE_OK&&effective){
  url_host(effective,g_last_http_host,sizeof(g_last_http_host));
 }else url_host(url,g_last_http_host,sizeof(g_last_http_host));
 if(rc!=CURLE_OK)g_last_http_errno=(int)rc;
 curl_easy_cleanup(curl);
 if(written)*written=transfer.written;
 if(download_cancelled())return -5;
 if(rc!=CURLE_OK)return -260000000-(int)rc;
 return 0;
}
int wb_model_download_https_verified(const char*url,const char*filename,uint64_t expected_size,const char*expected_sha256,WbModelDownloadProgress progress,void*user){
 char final_path[256],part_path[264];
 int result=-1,append=0,init_result,transfer_result;
 uint64_t existing=0,received=0,transferred=0;
 long status=0;
 FILE*fp=NULL;
 struct stat st;
 g_last_http_errno=0;g_last_http_host[0]='\0';
 if(!url||strncmp(url,"https://",8)!=0)return -11;
 if(!safe_filename(filename))return -12;
 if(!expected_sha256||strlen(expected_sha256)!=64)return -13;
 for(size_t i=0;i<64;++i)if(!((expected_sha256[i]>='0'&&expected_sha256[i]<='9')||(expected_sha256[i]>='a'&&expected_sha256[i]<='f')||(expected_sha256[i]>='A'&&expected_sha256[i]<='F')))return -13;
 if(mkdir("/data/ai-workbench",0700)!=0&&errno!=EEXIST)return -3;
 if(mkdir(WB_MODEL_DIR,0700)!=0&&errno!=EEXIST)return -3;
 if(snprintf(final_path,sizeof(final_path),"%s/%s",WB_MODEL_DIR,filename)>=(int)sizeof(final_path)||snprintf(part_path,sizeof(part_path),"%s.part",final_path)>=(int)sizeof(part_path))return -3;
 if(verify_file(final_path,expected_size,expected_sha256)==0)return 0;
 if(stat(part_path,&st)==0&&st.st_size>0)existing=(uint64_t)st.st_size;
 if(expected_size&&existing>expected_size){if(unlink(part_path)!=0)return -3;existing=0;}
 if(existing==expected_size&&expected_size){
  if(verify_file(part_path,expected_size,expected_sha256)==0){if(rename(part_path,final_path)==0)return 0;return -3;}
  if(unlink(part_path)!=0)return -3;
  existing=0;
 }
 if(download_cancelled())return -5;
 init_result=http_initialize();if(init_result!=0)return init_result;
 append=existing>0;
 fp=fopen(part_path,append?"ab":"wb");if(!fp)return -28;
 transfer_result=perform_transfer(url,fp,existing,expected_size,progress,user,existing,&status,&transferred);
 if(fflush(fp)!=0||fsync(fileno(fp))!=0){fclose(fp);fp=NULL;return -32;}
 if(fclose(fp)!=0){fp=NULL;return -32;}fp=NULL;
 if(transfer_result<0){result=transfer_result;goto done;}
 if(append&&status==200){
  /* The server ignored Range. Discard the mixed file and retry from byte zero. */
  fp=fopen(part_path,"wb");if(!fp)return -28;
  status=0;
  transfer_result=perform_transfer(url,fp,0,expected_size,progress,user,0,&status,&transferred);
  if(fflush(fp)!=0||fsync(fileno(fp))!=0){fclose(fp);fp=NULL;return -32;}
  if(fclose(fp)!=0){fp=NULL;return -32;}fp=NULL;
  if(transfer_result<0){result=transfer_result;goto done;}
  append=0;existing=0;
 }
 if(status!=200&&status!=206){result=-1000-(int)status;goto done;}
 if(status==206&&!append&&existing==0){result=-27;goto done;}
 received=existing+transferred;
 if(expected_size&&received!=expected_size){result=-33;goto done;}
 {int verify_result=verify_file(part_path,expected_size,expected_sha256);if(verify_result!=0){result=-40+verify_result;goto done;}}
 if(rename(part_path,final_path)!=0){result=-34;goto done;}
 result=0;
done:
 if(fp)fclose(fp);
 return result;
}
int wb_model_download_last_errno(void){return g_last_http_errno;}
const char *wb_model_download_last_host(void){return g_last_http_host;}
const char *wb_model_download_last_error(void){
 return g_last_http_errno?curl_easy_strerror((CURLcode)g_last_http_errno):"no transport error";
}
int wb_model_download_catalog(const char*model_id,WbModelDownloadProgress progress,void*user){
 const WbModelCatalogEntry*m=wb_model_catalog_find(model_id);
 if(!m)return -10;
 return wb_model_download_https_verified(m->download_url,m->filename,m->approximate_file_bytes,m->sha256,progress,user);
}
int wb_model_verify_catalog_file(const char*model_id){
 const WbModelCatalogEntry*m=wb_model_catalog_find(model_id);char path[256];
 if(!m)return -10;
 if(snprintf(path,sizeof(path),"%s/%s",WB_MODEL_DIR,m->filename)>=(int)sizeof(path))return -3;
 return verify_file(path,m->approximate_file_bytes,m->sha256);
}
