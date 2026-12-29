#define _XOPEN_SOURCE 700
#include "workbench_model_download_ps4.h"

#include <stdbool.h>
#include <orbis/Http.h>
#include <orbis/Net.h>
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>

#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define WB_MODEL_DIR "/data/ai-workbench/models"
#define WB_NET_POOL_SIZE (4u * 1024u)
#define WB_HTTP_AGENT "PS4-AI-Workbench/0.1"
#define WB_DOWNLOAD_CHUNK (64u * 1024u)

static int g_net_pool = -1;
static int g_ssl_ctx = -1;
static int g_http_ctx = -1;

static int http_initialize(void) {
    int rc;
    if (g_http_ctx > 0) return 0;
    if (sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET) < 0 ||
        sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP) < 0 ||
        sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL) < 0) return -1;
    rc = sceNetInit();
    if (rc < 0) return -1;
    g_net_pool = sceNetPoolCreate("wbModelNet", WB_NET_POOL_SIZE, 0);
    if (g_net_pool < 0) return -1;
    g_ssl_ctx = sceSslInit(SSL_POOLSIZE);
    if (g_ssl_ctx < 0) return -1;
    g_http_ctx = sceHttpInit(g_net_pool, g_ssl_ctx, LIBHTTP_POOLSIZE);
    if (g_http_ctx < 0) return -1;
    return 0;
}

static int safe_filename(const char *name) {
    const char *p;
    if (!name || !*name || strstr(name, "..") || strchr(name, '/') ||
        strchr(name, '\\') || strlen(name) > 120) return 0;
    for (p = name; *p; ++p) {
        if ((unsigned char)*p < 32) return 0;
    }
    return 1;
}

static void close_request(int req, int conn, int tpl) {
    if (req > 0) (void)sceHttpDeleteRequest(req);
    if (conn > 0) (void)sceHttpDeleteConnection(conn);
    if (tpl > 0) (void)sceHttpDeleteTemplate(tpl);
}

int wb_model_download_https(const char *url, const char *filename,
                            uint64_t expected_size,
                            WbModelDownloadProgress progress, void *user) {
    char final_path[256], part_path[264], range[64];
    int tpl = -1, conn = -1, req = -1, status = 0, len_type = 0;
    size_t content_length = 0;
    uint8_t buffer[WB_DOWNLOAD_CHUNK];
    uint64_t existing = 0, received = 0, total = 0;
    FILE *fp = NULL;
    int result = -1, append = 0;

    if (!url || strncmp(url, "https://", 8) != 0 || !safe_filename(filename)) return -1;
    if (http_initialize() != 0) return -2;
    if (mkdir("/data/ai-workbench", 0700) != 0 && errno != EEXIST) return -3;
    if (mkdir(WB_MODEL_DIR, 0700) != 0 && errno != EEXIST) return -3;
    if (snprintf(final_path, sizeof(final_path), "%s/%s", WB_MODEL_DIR, filename) >= (int)sizeof(final_path) ||
        snprintf(part_path, sizeof(part_path), "%s.part", final_path) >= (int)sizeof(part_path)) return -3;

    {
        struct stat st;
        if (stat(part_path, &st) == 0 && st.st_size > 0) existing = (uint64_t)st.st_size;
    }
    if (expected_size && existing > expected_size) {
        if (unlink(part_path) != 0) return -3;
        existing = 0;
    }

    tpl = sceHttpCreateTemplate(g_http_ctx, WB_HTTP_AGENT, ORBIS_HTTP_VERSION_1_1, 1);
    if (tpl < 0) goto cleanup;
    /* Deliberately leave the platform certificate verification enabled. */
    conn = sceHttpCreateConnectionWithURL(tpl, url, 1);
    if (conn < 0) goto cleanup;
    req = sceHttpCreateRequestWithURL(conn, ORBIS_METHOD_GET, url, 0);
    if (req < 0) goto cleanup;

    if (existing) {
        (void)snprintf(range, sizeof(range), "bytes=%llu-", (unsigned long long)existing);
        if (sceHttpAddRequestHeader(req, "Range", range, 0) < 0) goto cleanup;
    }
    if (sceHttpSendRequest(req, NULL, 0) < 0) goto cleanup;
    if (sceHttpGetStatusCode(req, &status) < 0) goto cleanup;

    if (existing && status == 206) append = 1;
    else if (status == 200) { existing = 0; append = 0; }
    else goto cleanup;

    if (sceHttpGetResponseContentLength(req, &len_type, &content_length) == 0 &&
        len_type == ORBIS_HTTP_CONTENTLEN_EXIST) {
        total = (uint64_t)content_length + (append ? existing : 0);
    }
    if (expected_size && total && total != expected_size) goto cleanup;

    fp = fopen(part_path, append ? "ab" : "wb");
    if (!fp) goto cleanup;
    received = existing;
    for (;;) {
        int n = sceHttpReadData(req, buffer, sizeof(buffer));
        if (n < 0) goto cleanup;
        if (n == 0) break;
        if (fwrite(buffer, 1, (size_t)n, fp) != (size_t)n) goto cleanup;
        received += (uint64_t)n;
        if (expected_size && received > expected_size) goto cleanup;
        if (progress) progress(received, expected_size ? expected_size : total, user);
    }
    if (fflush(fp) != 0 || fsync(fileno(fp)) != 0) goto cleanup;
    if (fclose(fp) != 0) { fp = NULL; goto cleanup; }
    fp = NULL;

    if (expected_size && received != expected_size) goto cleanup;
    {
        FILE *check = fopen(part_path, "rb");
        unsigned char magic[4];
        size_t n;
        if (!check) goto cleanup;
        n = fread(magic, 1, sizeof(magic), check);
        fclose(check);
        if (n != 4 || memcmp(magic, "GGUF", 4) != 0) goto cleanup;
    }
    if (rename(part_path, final_path) != 0) goto cleanup;
    result = 0;

cleanup:
    if (fp) fclose(fp);
    close_request(req, conn, tpl);
    return result;
}
