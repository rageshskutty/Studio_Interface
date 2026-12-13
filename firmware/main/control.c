#include "control.h"
#include "pipeline.h"
#include "modules.h"
#include "codecs.h"
#include "audio_io.h"
#include "net_audio.h"
#include "esp_http_server.h"
#include "mdns.h"
#include "cJSON.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

static const char *TAG = "control";

typedef struct { const char *name; uint16_t id; } pname_t;
static const pname_t P_HPF[] = { { "freq_hz", HPF_FREQ }, { "q", HPF_Q }, { 0 } };
static const pname_t P_COMP[] = { { "threshold_db", COMP_THRESH }, { "ratio", COMP_RATIO }, { "knee_db", COMP_KNEE },
    { "attack_ms", COMP_ATTACK_MS }, { "release_ms", COMP_RELEASE_MS }, { "makeup_db", COMP_MAKEUP }, { "rms_mix", COMP_RMS_MIX }, { 0 } };
static const pname_t P_SAT[] = { { "drive_db", SAT_DRIVE }, { "asym", SAT_ASYM }, { "mix", SAT_MIX }, { "tone_hz", SAT_TONE_HZ }, { "out_db", SAT_OUT }, { 0 } };
static const pname_t P_DEESS[] = { { "freq_hz", DEESS_FREQ }, { "q", DEESS_Q }, { "threshold_db", DEESS_THRESH }, { "ratio", DEESS_RATIO },
    { "range_db", DEESS_RANGE }, { "attack_ms", DEESS_ATTACK_MS }, { "release_ms", DEESS_RELEASE_MS }, { 0 } };
static const pname_t P_FDN[] = { { "predelay_ms", FDN_PREDELAY_MS }, { "size", FDN_SIZE }, { "decay_s", FDN_DECAY_S }, { "damp_hz", FDN_DAMP_HZ },
    { "mod_depth", FDN_MOD_DEPTH }, { "mod_rate_hz", FDN_MOD_RATE }, { "width", FDN_WIDTH }, { 0 } };
/* eq and dyneq use "b<band>.<field>" or a raw numeric id */
static const char *EQ_F[] = { "type", "freq_hz", "q", "gain_db" };
static const char *DQ_F[] = { "type", "freq_hz", "q", "gain_db", "threshold_db", "ratio", "attack_ms", "release_ms", "range_db" };

static const struct { const char *name; int index; const pname_t *p; } MODS[] = {
    { "hpf", PL_M_HPF, P_HPF }, { "dyneq", PL_M_DYNEQ, NULL }, { "comp", PL_M_COMP, P_COMP },
    { "sat", PL_M_SAT, P_SAT }, { "eq", PL_M_EQ, NULL }, { "deess", PL_M_DEESS, P_DEESS },
};

static int lookup(const pname_t *t, const char *s) { for (; t && t->name; t++) if (!strcmp(t->name, s)) return t->id; return -1; }

static int band_field(const char *s, const char *const *fields, int nf, int per_band, int bands)
{
    /* "b2.gain_db" -> 2*per_band + index("gain_db"); or a plain integer id */
    char *end;
    long id = strtol(s, &end, 10);
    if (*s && !*end) return (int)id;
    if (s[0] != 'b') return -1;
    int b = (int)strtol(s + 1, &end, 10);
    if (*end != '.' || b < 0 || b >= bands) return -1;
    for (int i = 0; i < nf; i++) if (!strcmp(end + 1, fields[i])) return b * per_band + i;
    return -1;
}

/* Applies one "set". Returns 0 or a negative error. */
static int set_path(const char *path, double v)
{
    char buf[64];
    strncpy(buf, path, sizeof buf - 1); buf[sizeof buf - 1] = 0;
    char *a = strtok(buf, "."), *b = strtok(NULL, "."), *c = strtok(NULL, "");
    if (!a || !b) return -1;
    if (!strcmp(a, "mix")) {
        if (!strcmp(b, "wet_db")) g_pl.mix.wet_gain = powf(10, (float)v / 20);
        else if (!strcmp(b, "play_db")) g_pl.mix.play_gain = powf(10, (float)v / 20);
        else if (!strcmp(b, "dry1_db")) g_pl.mix.dry_gain[0] = powf(10, (float)v / 20);
        else if (!strcmp(b, "dry2_db")) g_pl.mix.dry_gain[1] = powf(10, (float)v / 20);
        else return -1;
        return 0;
    }
    if (!strcmp(a, "reverb")) {
        int id = lookup(P_FDN, b);
        return id < 0 ? -1 : dsp_chain_set(&g_pl.reverb, 0, (uint16_t)id, (float)v);
    }
    if (!strcmp(a, "out") && !strcmp(b, "ceiling_db")) {
        dsp_chain_set(&g_pl.limit[0], 0, LIM_CEILING, (float)v);
        return dsp_chain_set(&g_pl.limit[1], 0, LIM_CEILING, (float)v);
    }
    if (a[0] == 'c' && a[1] == 'h' && (a[2] == '1' || a[2] == '2') && !a[3]) {
        int ch = a[2] - '1';
        if (!strcmp(b, "gain_db")) return codecs_set_gain_db(ch, (int)v) == ESP_OK ? 0 : -2;
        if (!strcmp(b, "pan")) { g_pl.pan[ch] = fmaxf(-1, fminf(1, (float)v)); return 0; }
        if (!strcmp(b, "send_db")) { g_pl.reverb_send[ch] = powf(10, (float)v / 20); return 0; }
        if (!c) return -1;
        for (unsigned m = 0; m < sizeof MODS / sizeof MODS[0]; m++) {
            if (strcmp(b, MODS[m].name)) continue;
            int id = MODS[m].p ? lookup(MODS[m].p, c)
                   : (MODS[m].index == PL_M_EQ ? band_field(c, EQ_F, 4, 4, EQ_BANDS)
                                               : band_field(c, DQ_F, DQ_FIELDS, DQ_FIELDS, DYNEQ_BANDS));
            if (id < 0) { char *e; long n = strtol(c, &e, 10); if (!*e) id = (int)n; }
            return id < 0 ? -1 : dsp_chain_set(&g_pl.chain[ch], MODS[m].index, (uint16_t)id, (float)v);
        }
    }
    return -1;
}

static int db(float lin) { return lin > 1e-6f ? (int)lrintf(20 * log10f(lin) * 10) : -1200; }  /* 0.1 dB units */

int control_apply_json(const char *json, char *reply, int cap)
{
    cJSON *j = cJSON_Parse(json);
    const char *op = j ? cJSON_GetStringValue(cJSON_GetObjectItem(j, "op")) : NULL;
    int r = 0;
    if (!op) { snprintf(reply, cap, "{\"ok\":false,\"error\":\"bad json\"}"); r = -1; }
    else if (!strcmp(op, "set")) {
        const char *path = cJSON_GetStringValue(cJSON_GetObjectItem(j, "path"));
        cJSON *val = cJSON_GetObjectItem(j, "value");
        r = (path && cJSON_IsNumber(val)) ? set_path(path, val->valuedouble) : -1;
        snprintf(reply, cap, r ? "{\"ok\":false,\"error\":\"bad path or value\",\"path\":\"%s\"}" : "{\"ok\":true}", path ? path : "");
    } else if (!strcmp(op, "meters")) {
        float gr1 = mod_comp_gr_db(dsp_chain_state(&g_pl.chain[0], PL_M_COMP));
        float gr2 = mod_comp_gr_db(dsp_chain_state(&g_pl.chain[1], PL_M_COMP));
        snprintf(reply, cap, "{\"in\":[%.1f,%.1f],\"out\":[%.1f,%.1f],\"gr\":[%.1f,%.1f]}",
                 db(g_pl.meter_in[0]) / 10.0, db(g_pl.meter_in[1]) / 10.0,
                 db(g_pl.meter_out[0]) / 10.0, db(g_pl.meter_out[1]) / 10.0, gr1, gr2);
    } else if (!strcmp(op, "stats")) {
        uint32_t b, o, u; audio_io_get_stats(&b, &o, &u);
        net_audio_stats_t n; net_audio_get_stats(&n);
        snprintf(reply, cap, "{\"blocks\":%lu,\"i2s_overruns\":%lu,\"i2s_underruns\":%lu,\"tx\":%lu,\"rx\":%lu,"
                 "\"play_underruns\":%lu,\"play_late\":%lu,\"cap_dropped\":%lu}",
                 (unsigned long)b, (unsigned long)o, (unsigned long)u, (unsigned long)n.tx_pkts, (unsigned long)n.rx_pkts,
                 (unsigned long)g_pl.play.underruns, (unsigned long)g_pl.play.rx_late, (unsigned long)g_pl.cap_dropped);
    } else if (!strcmp(op, "preset.apply")) {
        /* {"op":"preset.apply","ch":[1,2],"preset":{schema/preset.schema.json}} */
        cJSON *p = cJSON_GetObjectItem(j, "preset"), *chain = p ? cJSON_GetObjectItem(p, "chain") : NULL, *it;
        int bad = 0, n = 0;
        cJSON_ArrayForEach(it, chain) {
            const char *mod = cJSON_GetStringValue(cJSON_GetObjectItem(it, "module"));
            cJSON *params = cJSON_GetObjectItem(it, "params"), *kv;
            int mi = -1;
            for (unsigned m = 0; m < sizeof MODS / sizeof MODS[0]; m++) if (mod && !strcmp(mod, MODS[m].name)) mi = MODS[m].index;
            if (mi < 0) { bad++; continue; }
            cJSON_ArrayForEach(kv, params) {
                for (int ch = 0; ch < 2; ch++)
                    if (dsp_chain_set(&g_pl.chain[ch], mi, (uint16_t)atoi(kv->string), (float)kv->valuedouble)) bad++;
                n++;
            }
        }
        snprintf(reply, cap, "{\"ok\":%s,\"applied\":%d,\"rejected\":%d}", bad ? "false" : "true", n, bad);
        r = bad ? -1 : 0;
    } else { snprintf(reply, cap, "{\"ok\":false,\"error\":\"unknown op\"}"); r = -1; }
    cJSON_Delete(j);
    return r;
}

static esp_err_t ws_handler(httpd_req_t *req)
{
    if (req->method == HTTP_GET) return ESP_OK;   /* handshake */
    httpd_ws_frame_t f = { .type = HTTPD_WS_TYPE_TEXT };
    if (httpd_ws_recv_frame(req, &f, 0) != ESP_OK || f.len == 0 || f.len > 8192) return ESP_FAIL;
    char *buf = calloc(1, f.len + 1);
    if (!buf) return ESP_ERR_NO_MEM;
    f.payload = (uint8_t *)buf;
    esp_err_t e = httpd_ws_recv_frame(req, &f, f.len);
    if (e == ESP_OK) {
        char reply[384];
        control_apply_json(buf, reply, sizeof reply);
        httpd_ws_frame_t out = { .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)reply, .len = strlen(reply) };
        e = httpd_ws_send_frame(req, &out);
    }
    free(buf);
    return e;
}

esp_err_t control_start(void)
{
    httpd_handle_t srv = NULL;
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.core_id = 0;
    ESP_ERROR_CHECK(httpd_start(&srv, &cfg));
    static const httpd_uri_t ws = { .uri = "/ws", .method = HTTP_GET, .handler = ws_handler, .is_websocket = true };
    httpd_register_uri_handler(srv, &ws);
    ESP_ERROR_CHECK(mdns_init());
    mdns_hostname_set("p4net");
    mdns_instance_name_set("P4-Net audio interface");
    mdns_service_add(NULL, "_p4net", "_tcp", 80, NULL, 0);
    ESP_LOGI(TAG, "ws://p4net.local/ws ready");
    return ESP_OK;
}
