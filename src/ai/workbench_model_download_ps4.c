#define _XOPEN_SOURCE 700
#include "workbench_model_download_ps4.h"
#include "workbench_model_catalog.h"
#include "workbench_sha256.h"
#include <stdbool.h>
#include <orbis/Http.h>
#include <orbis/Net.h>
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>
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
#define WB_NET_POOL_SIZE (1024u*1024u) /* HTTP/TLS buffers need substantially more than 4 KiB. */
#define WB_HTTP_AGENT "PS4-AI-Workbench/0.2"
#define WB_DOWNLOAD_CHUNK (64u*1024u)
static int g_net_pool=-1,g_ssl_ctx=-1,g_http_ctx=-1;
static int g_last_http_errno;
static char g_last_http_host[256];
static pthread_mutex_t g_cancel_lock=PTHREAD_MUTEX_INITIALIZER;
static int g_cancel_requested;
static int download_cancelled(void){int value;pthread_mutex_lock(&g_cancel_lock);value=g_cancel_requested;pthread_mutex_unlock(&g_cancel_lock);return value;}
#define WB_CA_BUNDLE_PATH "/app0/assets/cacert.pem"
#define WB_CA_MAX_BYTES (1024u*1024u)
#define WB_CA_MAX_CERTS 256u
static char *g_ca_bundle;
static SslPem g_ca_pem[WB_CA_MAX_CERTS];
static SslPem *g_ca_refs[WB_CA_MAX_CERTS];
static int g_ca_bundle_loaded;
static int load_https_ca_bundle(void){
 static const char begin_marker[]="-----BEGIN CERTIFICATE-----";
 static const char end_marker[]="-----END CERTIFICATE-----";
 FILE *fp;long file_size;size_t got,count=0;char *cursor,*begin,*end,*after;int native_result;
 if(g_ca_bundle_loaded)return 0;
 if(!g_ca_bundle){
  fp=fopen(WB_CA_BUNDLE_PATH,"rb");if(!fp)return -7;
  if(fseek(fp,0,SEEK_END)!=0||(file_size=ftell(fp))<=0||(unsigned long)file_size>WB_CA_MAX_BYTES||fseek(fp,0,SEEK_SET)!=0){fclose(fp);return -8;}
  g_ca_bundle=(char*)malloc((size_t)file_size+1u);if(!g_ca_bundle){fclose(fp);return -8;}
  got=fread(g_ca_bundle,1,(size_t)file_size,fp);
  if(fclose(fp)!=0||got!=(size_t)file_size){free(g_ca_bundle);g_ca_bundle=NULL;return -8;}
  g_ca_bundle[file_size]='\0';cursor=g_ca_bundle;
  memset(g_ca_pem,0,sizeof(g_ca_pem));memset(g_ca_refs,0,sizeof(g_ca_refs));
  for(;;){
   begin=strstr(cursor,begin_marker);end=strstr(cursor,end_marker);
   if(!begin){if(end){free(g_ca_bundle);g_ca_bundle=NULL;return -8;}break;}
   if(end&&end<begin){free(g_ca_bundle);g_ca_bundle=NULL;return -8;}
   if(count>=WB_CA_MAX_CERTS){free(g_ca_bundle);g_ca_bundle=NULL;return -8;}
   end=strstr(begin+sizeof(begin_marker)-1u,end_marker);if(!end){free(g_ca_bundle);g_ca_bundle=NULL;return -8;}
   after=end+sizeof(end_marker)-1u;if(*after=='\r')++after;if(*after=='\n')++after;
   g_ca_pem[count].ptr=begin;g_ca_pem[count].size=(size_t)(after-begin);
   g_ca_refs[count]=&g_ca_pem[count];++count;cursor=after;
  }
  if(count==0){free(g_ca_bundle);g_ca_bundle=NULL;return -8;}
 }
 native_result=sceHttpsLoadCert(g_http_ctx,(int32_t)count,g_ca_refs,NULL,NULL);
 if(native_result<0){g_last_http_errno=native_result;return -9;}
 g_ca_bundle_loaded=1;return 0;
}
void wb_model_download_cancel(void){pthread_mutex_lock(&g_cancel_lock);g_cancel_requested=1;pthread_mutex_unlock(&g_cancel_lock);}
void wb_model_download_clear_cancel(void){pthread_mutex_lock(&g_cancel_lock);g_cancel_requested=0;pthread_mutex_unlock(&g_cancel_lock);}
static int http_initialize(void){
 if(g_http_ctx>0)return load_https_ca_bundle();
 if(sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET)<0||sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP)<0||sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL)<0)return -1;
 if(sceNetInit()<0)return -1;
 g_net_pool=sceNetPoolCreate("wbModelNet",WB_NET_POOL_SIZE,0);if(g_net_pool<0)return -1;
 g_ssl_ctx=sceSslInit(SSL_POOLSIZE);if(g_ssl_ctx<0)return -1;
 g_http_ctx=sceHttpInit(g_net_pool,g_ssl_ctx,LIBHTTP_POOLSIZE);if(g_http_ctx<0)return -1;return load_https_ca_bundle();
}
static int safe_filename(const char*n){const char*p;if(!n||!*n||strstr(n,"..")||strchr(n,'/')||strchr(n,'\\')||strlen(n)>120)return 0;for(p=n;*p;++p)if((unsigned char)*p<32)return 0;return 1;}
static void close_request(int r,int c,int t){if(r>0)(void)sceHttpDeleteRequest(r);if(c>0)(void)sceHttpDeleteConnection(c);if(t>0)(void)sceHttpDeleteTemplate(t);}
static void url_host(const char *url,char *out,size_t cap){
 const char *p,*end;size_t n;
 if(!out||cap==0)return;out[0]='\\0';if(!url)return;
 p=strstr(url,"://");p=p?p+3:url;end=p;
 while(*end&&*end!='/'&&*end!='?'&&*end!='#')++end;
 n=(size_t)(end-p);if(n>=cap)n=cap-1u;memcpy(out,p,n);out[n]='\\0';
}
static int response_location(int req,char *out,size_t cap){
 char *raw=NULL,*line,*end;size_t raw_size=0,n;int rc;
 if(!out||cap<2)return -1;out[0]='\\0';
 rc=sceHttpGetAllResponseHeaders(req,&raw,&raw_size);
 if(rc<0||!raw||raw_size==0||raw_size>65536u)return -1;
 line=raw;end=raw+raw_size;
 while(line<end){
  char *next=memchr(line,'\n',(size_t)(end-line));if(!next)next=end;
  n=(size_t)(next-line);while(n&&(line[n-1]=='\\r'||line[n-1]=='\n'))--n;
  if(n>9&&strncasecmp(line,"Location:",9)==0){
   size_t start=9;while(start<n&&(line[start]==' '||line[start]=='\\t'))++start;
   n-=start;if(n==0||n>=cap)return -1;
   memcpy(out,line+start,n);out[n]='\\0';
   return strncmp(out,"https://",8)==0?0:-2;
  }
  line=next<end?next+1:end;
 }
 return -1;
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
 wb_sha256_final(&c,digest);wb_sha256_hex(digest,hex);return expected_sha&&strcmp(hex,expected_sha)!=0?-4:0;
}
int wb_model_download_https_verified(const char*url,const char*filename,uint64_t expected_size,const char*expected_sha256,WbModelDownloadProgress progress,void*user){
 char final_path[256],part_path[264],range[64],current_url[4096],next_url[4096],host_a[256],host_b[256];
 int tpl=-1,conn=-1,req=-1,status=0,len_type=0,result=-1,append=0,redirects=0;
 size_t content_length=0;
 uint8_t *buffer=NULL;
 uint64_t existing=0,received=0,total=0;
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
 if(existing==expected_size&&expected_size&&verify_file(part_path,expected_size,expected_sha256)==0){if(rename(part_path,final_path)==0)return 0;return -3;}
 if(download_cancelled())return -5;
 {int init_result=http_initialize();if(init_result!=0)return init_result==-1?-2:init_result;}
 buffer=(uint8_t*)malloc(WB_DOWNLOAD_CHUNK);if(!buffer)return -6;
 tpl=sceHttpCreateTemplate(g_http_ctx,WB_HTTP_AGENT,ORBIS_HTTP_VERSION_1_1,1);
 if(tpl<0){result=-21;goto done;}
 /* Disable implicit redirects so TLS failures can be attributed to the exact endpoint. */
 sceHttpSetAutoRedirect(tpl, false);
 if(strlen(url)>=sizeof(current_url)){result=-36;goto done;}
 memcpy(current_url,url,strlen(url)+1u);
 for(;;){
  conn=sceHttpCreateConnectionWithURL(tpl,current_url,1);if(conn<0){result=-22;goto done;}
  req=sceHttpCreateRequestWithURL(conn,ORBIS_METHOD_GET,current_url,0);if(req<0){result=-23;goto done;}
  if(existing){snprintf(range,sizeof(range),"bytes=%llu-",(unsigned long long)existing);if(sceHttpAddRequestHeader(req,"Range",range,0)<0){result=-24;goto done;}}
  /* Capture the request-local Orbis errno before deleting the request. */
  {int send_result=sceHttpSendRequest(req,NULL,0);if(send_result<0){int last_errno=0;int errno_result=sceHttpGetLastErrno(req,&last_errno);url_host(current_url,host_a,sizeof(host_a));snprintf(g_last_http_host,sizeof(g_last_http_host),"%s",host_a);fprintf(stderr,"[WB-DL] TLS/request failed host=%s errno-query=%d raw=%d\n",host_a,errno_result,send_result);if(errno_result>=0){g_last_http_errno=last_errno;result=-260000000-(last_errno&0x00ffffff);}else result=-250000000-(send_result&0x00ffffff);goto done;}}
  if(sceHttpGetStatusCode(req,&status)<0){result=-26;goto done;}
  if(status==301||status==302||status==303||status==307||status==308){
   if(++redirects>8){result=-35;goto done;}
   if(response_location(req,next_url,sizeof(next_url))!=0){result=-35;goto done;}
   url_host(current_url,host_a,sizeof(host_a));url_host(next_url,host_b,sizeof(host_b));fprintf(stderr,"[WB-DL] redirect %d: %s -> %s\n",redirects,host_a,host_b);
   (void)sceHttpDeleteRequest(req);req=-1;(void)sceHttpDeleteConnection(conn);conn=-1;
   memcpy(current_url,next_url,strlen(next_url)+1u);
   continue;
  }
  break;
 }
 if(download_cancelled()){result=-5;goto done;}
 if(existing&&status==206)append=1;else if(status==200){existing=0;append=0;}else {result=-1000-status;goto done;}
 if(sceHttpGetResponseContentLength(req,&len_type,&content_length)==0&&len_type==ORBIS_HTTP_CONTENTLEN_EXIST)total=(uint64_t)content_length+(append?existing:0);
 if(expected_size&&total&&total!=expected_size){result=-27;goto done;}
 fp=fopen(part_path,append?"ab":"wb");if(!fp){result=-28;goto done;}
 received=existing;
 for(;;){int n;if(download_cancelled()){result=-5;goto done;}n=sceHttpReadData(req,buffer,WB_DOWNLOAD_CHUNK);if(n<0){result=-29;goto done;}if(n==0)break;if(fwrite(buffer,1,(size_t)n,fp)!=(size_t)n){result=-30;goto done;}received+=(uint64_t)n;if(expected_size&&received>expected_size){result=-31;goto done;}if(progress)progress(received,expected_size?expected_size:total,user);}
 if(fflush(fp)!=0||fsync(fileno(fp))!=0){result=-32;goto done;}
 if(fclose(fp)!=0){fp=NULL;goto done;}fp=NULL;
 if(expected_size&&received!=expected_size){result=-33;goto done;}
 {int verify_result=verify_file(part_path,expected_size,expected_sha256);if(verify_result!=0){result=-40+verify_result;goto done;}}
 if(rename(part_path,final_path)!=0){result=-34;goto done;}
 result=0;
done:
 if(fp)fclose(fp);close_request(req,conn,tpl);free(buffer);return result;
}
int wb_model_download_last_errno(void){return g_last_http_errno;}
const char *wb_model_download_last_host(void){return g_last_http_host;}
int wb_model_download_catalog(const char*model_id,WbModelDownloadProgress progress,void*user){const WbModelCatalogEntry*m=wb_model_catalog_find(model_id);if(!m)return -10;return wb_model_download_https_verified(m->download_url,m->filename,m->approximate_file_bytes,m->sha256,progress,user);}
int wb_model_verify_catalog_file(const char*model_id){const WbModelCatalogEntry*m=wb_model_catalog_find(model_id);char path[256];if(!m)return -10;if(snprintf(path,sizeof(path),"%s/%s",WB_MODEL_DIR,m->filename)>=(int)sizeof(path))return -3;return verify_file(path,m->approximate_file_bytes,m->sha256);}
