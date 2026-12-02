#include "web_server_manager.hpp"
#include "core/registry.hpp"
#include "core/parser.hpp"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include "managers/config_manager.hpp"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <stdio.h>
#include <string.h>
#include <string>

namespace eshell {

void* WebServerManager::server_handle_ = nullptr;

static const char HTML_PAGE[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <link rel="icon" href="data:,">
  <title>esh@esp32: ~</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    html, body {
      background: #000;
      color: #c0c0c0;
      font-family: 'Courier New', Courier, monospace;
      font-size: 14px;
      line-height: 1.4;
      height: 100%;
      overflow: hidden;
    }
    #wrap {
      display: flex;
      flex-direction: column;
      height: 100%;
      padding: 10px 14px;
    }
    #top {
      color: #555;
      border-bottom: 1px solid #1a1a1a;
      padding-bottom: 6px;
      margin-bottom: 8px;
      display: flex;
      justify-content: space-between;
      font-size: 12px;
    }
    #top a { color: #888; text-decoration: none; }
    #top a:hover { color: #fff; text-decoration: underline; }
    #term {
      flex: 1;
      overflow-y: auto;
      white-space: pre-wrap;
      word-break: break-all;
    }
    #cmd-line {
      display: flex;
      align-items: center;
      margin-top: 4px;
    }
    .prompt {
      color: #00ff66;
      font-weight: bold;
      margin-right: 8px;
      user-select: none;
    }
    #in {
      flex: 1;
      background: transparent;
      border: none;
      outline: none;
      color: #fff;
      font-family: inherit;
      font-size: inherit;
    }
    #login-box {
      color: #aaa;
      margin-top: 30px;
    }
    #login-box input {
      background: #000;
      border: 1px solid #333;
      color: #fff;
      font-family: inherit;
      padding: 4px 8px;
      outline: none;
    }
  </style>
</head>
<body>
  <div id="wrap">
    <div id="top">
      <span>E-Shell v1.0.1 (FreeRTOS)</span>
      <span><a href="/update">[OTA Update]</a></span>
    </div>

    <!-- Login screen -->
    <div id="login-box" style="display:none;">
      <p>E-Shell Embedded Web Console</p>
      <p style="margin-top:10px;">eshell login: <b>admin</b></p>
      <p style="margin-top:6px;">Password: <input type="password" id="pass" autofocus /> <span id="err" style="color:#f44;"></span></p>
    </div>

    <!-- Main terminal -->
    <div id="main-term" style="display:none; flex:1; flex-direction:column; overflow:hidden;">
      <div id="term">E-Shell v1.0.1 (Core Platform) ESP32-D0WD-V3 240MHz
Type 'help' for available system commands.
</div>
      <div id="cmd-line">
        <span class="prompt" id="prmt">esh:/$</span>
        <input type="text" id="in" autofocus autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" />
      </div>
    </div>
  </div>

  <script>
    const t = document.getElementById('term');
    const inp = document.getElementById('in');
    const pInp = document.getElementById('pass');
    const lBox = document.getElementById('login-box');
    const mTerm = document.getElementById('main-term');
    const prmt = document.getElementById('prmt');
    const err = document.getElementById('err');
    let hist = [], hIdx = -1, isLocked = true;

    function curPrompt() { return isLocked ? 'esh:/$' : 'esh:/#'; }
    function updatePromptUI(locked) {
      isLocked = locked;
      prmt.textContent = curPrompt();
      prmt.style.color = isLocked ? '#00ff66' : '#ff5555';
    }

    async function syncLockState() {
      try {
        const token = sessionStorage.getItem('esh_token') || '';
        const r = await fetch('/api/cmd?c=&auth=' + encodeURIComponent(token), {
          headers: { 'X-Auth-Token': token }
        });
        const lockHdr = r.headers.get('X-Lock-State');
        if (lockHdr !== null) updatePromptUI(lockHdr === '1');
      } catch (ex) {}
    }

    function checkAuth() {
      if (sessionStorage.getItem('esh_auth') === '1') {
        lBox.style.display = 'none';
        mTerm.style.display = 'flex';
        syncLockState();
        inp.focus();
      } else {
        lBox.style.display = 'block';
        mTerm.style.display = 'none';
        pInp.focus();
      }
    }
    checkAuth();

    pInp.addEventListener('keydown', async (e) => {
      if (e.key === 'Enter') {
        try {
          const pass = pInp.value;
          const r = await fetch('/api/login', { method: 'POST', body: pass });
          if (r.ok) {
            sessionStorage.setItem('esh_auth', '1');
            sessionStorage.setItem('esh_token', pass);
            checkAuth();
          } else {
            err.textContent = 'Login incorrect';
            pInp.value = '';
          }
        } catch (ex) {
          err.textContent = 'Network error';
        }
      }
    });

    function clean(s) { return s.replace(/\x1B\[[0-9;]*[a-zA-Z]/g, ''); }
    function pr(s) { t.textContent += clean(s); t.scrollTop = t.scrollHeight; }

    async function exec(cmd) {
      if (!cmd.trim()) { pr('\n' + curPrompt() + ' '); return; }
      const c = cmd.trim();
      if (c === 'clear' || c === 'cls') {
        hist.push(cmd); hIdx = hist.length;
        t.textContent = ''; inp.value = '';
        return;
      }
      hist.push(cmd); hIdx = hist.length;
      pr('\n' + curPrompt() + ' ' + cmd + '\n');
      inp.value = ''; inp.disabled = true;
      try {
        const token = sessionStorage.getItem('esh_token') || '';
        const r = await fetch('/api/cmd?c=' + encodeURIComponent(cmd) + '&auth=' + encodeURIComponent(token), {
          headers: { 'X-Auth-Token': token }
        });
        if (r.status === 401) {
          sessionStorage.removeItem('esh_auth');
          sessionStorage.removeItem('esh_token');
          err.textContent = 'Session expired or unauthorized. Please login.';
          checkAuth();
          return;
        }
        const lockHdr = r.headers.get('X-Lock-State');
        if (lockHdr !== null) updatePromptUI(lockHdr === '1');
        const out = await r.text();
        pr(out);
      } catch (e) {
        pr('Error: ' + e.message + '\n');
      } finally {
        inp.disabled = false;
        inp.focus();
        t.scrollTop = t.scrollHeight;
      }
    }

    inp.addEventListener('keydown', (e) => {
      if (e.key === 'Enter') {
        exec(inp.value);
      } else if (e.key === 'ArrowUp') {
        e.preventDefault();
        if (hist.length > 0) {
          if (hIdx > 0) hIdx--;
          else hIdx = 0;
          inp.value = hist[hIdx];
        }
      } else if (e.key === 'ArrowDown') {
        e.preventDefault();
        if (hist.length > 0 && hIdx < hist.length - 1) {
          hIdx++;
          inp.value = hist[hIdx];
        } else {
          hIdx = hist.length;
          inp.value = '';
        }
      }
    });

    document.addEventListener('click', () => {
      if (mTerm.style.display !== 'none') inp.focus();
    });
  </script>
</body>
</html>
)rawliteral";

static const char OTA_PAGE[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <link rel="icon" href="data:,">
  <title>OTA Update</title>
  <style>
    body { background: #000; color: #ccc; font-family: 'Courier New', monospace; font-size: 14px; padding: 20px; }
    h3 { color: #fff; margin-bottom: 12px; }
    input[type=file] { margin: 12px 0; color: #aaa; }
    button { background: #111; color: #fff; border: 1px solid #444; padding: 6px 14px; font-family: inherit; cursor: pointer; }
    button:hover { background: #222; }
    #st { margin-top: 12px; }
    a { color: #888; text-decoration: none; display: inline-block; margin-top: 16px; }
    a:hover { color: #fff; text-decoration: underline; }
  </style>
</head>
<body>
  <h3>[ ESP32 Dual-Bank OTA Update ]</h3>
  <p>Select firmware.bin to flash over Wi-Fi:</p>
  <input type="file" id="f" accept=".bin" /><br>
  <button onclick="up()">Flash Firmware</button>
  <div id="st"></div>
  <a href="/">&lt; Return to Shell</a>
  <script>
    async function up() {
      const fi = document.getElementById('f'), st = document.getElementById('st');
      if (!fi.files.length) { st.textContent = 'Error: no file selected'; return; }
      st.textContent = 'Flashing ' + (fi.files[0].size/1024).toFixed(1) + ' KB...';
      try {
        const token = sessionStorage.getItem('esh_token') || '';
        const r = await fetch('/update', {
          method: 'POST',
          headers: { 'X-Auth-Token': token },
          body: fi.files[0]
        });
        if (r.status === 401) {
          st.textContent = 'Error: Unauthorized (401). Please login on the main Shell page first.';
        } else if (r.ok) {
          st.textContent = 'OK: Flash complete. Rebooting in 8s...';
          setTimeout(() => location.href = '/', 8000);
        } else {
          st.textContent = 'Error: Flash failed';
        }
      } catch (e) {
        st.textContent = 'Done or disconnected. Reconnecting...';
        setTimeout(() => location.href = '/', 6000);
      }
    }
  </script>
</body>
</html>
)rawliteral";

static void url_decode(char* src) {
    char* dst = src;
    while (*src) {
        if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else if (*src == '%' && src[1] && src[2]) {
            char hex[3] = { src[1], src[2], '\0' };
            int val = 0;
            if (sscanf(hex, "%x", &val) == 1) {
                *dst++ = (char)val;
                src += 3;
            } else {
                *dst++ = *src++;
            }
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

static bool is_authorized(httpd_req_t *req) {
    std::string expected_pass = ConfigManager::get_string("web_pass", ESH_DEFAULT_WEB_PASS);
    if (expected_pass.empty()) {
        return true;
    }

    // 1. Header: X-Auth-Token
    char token_hdr[64] = {0};
    if (httpd_req_get_hdr_value_str(req, "X-Auth-Token", token_hdr, sizeof(token_hdr)) == ESP_OK) {
        if (expected_pass == token_hdr) return true;
    }

    // 2. Query parameter: auth
    char query[512] = {0};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char auth_param[64] = {0};
        if (httpd_query_key_value(query, "auth", auth_param, sizeof(auth_param)) == ESP_OK) {
            url_decode(auth_param);
            if (expected_pass == auth_param) return true;
        }
    }

    // 3. Cookie: esh_token=...
    char cookie_hdr[128] = {0};
    if (httpd_req_get_hdr_value_str(req, "Cookie", cookie_hdr, sizeof(cookie_hdr)) == ESP_OK) {
        char* token = strstr(cookie_hdr, "esh_token=");
        if (token) {
            token += 10;
            char extracted[64] = {0};
            int i = 0;
            while (token[i] && token[i] != ';' && token[i] != ' ' && i < 63) {
                extracted[i] = token[i];
                i++;
            }
            extracted[i] = '\0';
            if (expected_pass == extracted) return true;
        }
    }

    return false;
}

static esp_err_t root_get_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, HTML_PAGE, strlen(HTML_PAGE));
    return ESP_OK;
}

static esp_err_t ota_get_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, OTA_PAGE, strlen(OTA_PAGE));
    return ESP_OK;
}

static esp_err_t ota_post_handler(httpd_req_t *req) {
    if (!is_authorized(req)) {
        httpd_resp_set_status(req, "401 Unauthorized");
        httpd_resp_send(req, "Unauthorized\n", 13);
        return ESP_OK;
    }

    esp_ota_handle_t ota_handle = 0;
    const esp_partition_t *update_partition = esp_ota_get_next_update_partition(NULL);

    if (!update_partition) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    if (req->content_len <= 0 || (size_t)req->content_len > update_partition->size) {
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_send(req, "Invalid firmware image size\n", 28);
        return ESP_FAIL;
    }

    esp_err_t err = esp_ota_begin(update_partition, OTA_SIZE_UNKNOWN, &ota_handle);
    if (err != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    char buf[1024];
    int remaining = req->content_len;

    while (remaining > 0) {
        int recv_len = httpd_req_recv(req, buf, (remaining > (int)sizeof(buf)) ? sizeof(buf) : remaining);
        if (recv_len <= 0) {
            if (recv_len == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            esp_ota_abort(ota_handle);
            httpd_resp_send_500(req);
            return ESP_FAIL;
        }

        err = esp_ota_write(ota_handle, buf, recv_len);
        if (err != ESP_OK) {
            esp_ota_abort(ota_handle);
            httpd_resp_send_500(req);
            return ESP_FAIL;
        }
        remaining -= recv_len;
    }

    err = esp_ota_end(ota_handle);
    if (err != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    err = esp_ota_set_boot_partition(update_partition);
    if (err != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, "OK", 2);

    xTaskCreate([](void*) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }, "ota_reboot", 2048, NULL, 5, NULL);

    return ESP_OK;
}

static SemaphoreHandle_t s_web_cmd_mutex = nullptr;

static esp_err_t cmd_get_handler(httpd_req_t *req) {
    if (!is_authorized(req)) {
        httpd_resp_set_status(req, "401 Unauthorized");
        httpd_resp_send(req, "\033[1;31m[ERROR]\033[0m 401 Unauthorized: Authentication required.\r\n", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }

    if (!s_web_cmd_mutex) {
        s_web_cmd_mutex = xSemaphoreCreateMutex();
    }

    char query[512] = {0};
    char cmd_param[512] = {0};

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        httpd_query_key_value(query, "c", cmd_param, sizeof(cmd_param));
    }

    url_decode(cmd_param);

    std::string captured_output;
    captured_output.reserve(1024);
    if (strlen(cmd_param) > 0) {
        char* argv[Parser::MAX_ARGS];
        int argc = Parser::tokenize(cmd_param, argv, Parser::MAX_ARGS);

        if (argc > 0) {
            if (s_web_cmd_mutex) xSemaphoreTake(s_web_cmd_mutex, portMAX_DELAY);
            set_capture_buffer(&captured_output);
            int status = CommandRegistry::instance().execute(argc, argv);
            release_capture_buffer();
            if (s_web_cmd_mutex) xSemaphoreGive(s_web_cmd_mutex);

            if (status != 0 && status != -1) {
                char err_buf[64];
                snprintf(err_buf, sizeof(err_buf), "\nExit code: %d", status);
                captured_output += err_buf;
            }
        }
    }

    httpd_resp_set_hdr(req, "X-Lock-State", ConfigManager::is_locked() ? "1" : "0");
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, captured_output.c_str(), captured_output.length());
    return ESP_OK;
}

static esp_err_t login_post_handler(httpd_req_t *req) {
    char buf[64] = {0};
    int ret = httpd_req_recv(req, buf, sizeof(buf) - 1);
    std::string expected_pass = ConfigManager::get_string("web_pass", ESH_DEFAULT_WEB_PASS);
    if ((ret > 0 && expected_pass == buf) || expected_pass.empty()) {
        char cookie_buf[128];
        snprintf(cookie_buf, sizeof(cookie_buf), "esh_token=%s; Path=/; SameSite=Strict", expected_pass.c_str());
        httpd_resp_set_hdr(req, "Set-Cookie", cookie_buf);
        httpd_resp_set_type(req, "text/plain");
        httpd_resp_send(req, "OK", 2);
        return ESP_OK;
    }
    httpd_resp_set_status(req, "401 Unauthorized");
    httpd_resp_send(req, "FAIL", 4);
    return ESP_OK;
}

static esp_err_t favicon_get_handler(httpd_req_t *req) {
    httpd_resp_set_status(req, "204 No Content");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

bool WebServerManager::start(uint16_t port) {
    if (server_handle_) return true;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = port;
    config.max_uri_handlers = 12;
    config.stack_size = 6144;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 5;
    config.send_wait_timeout = 5;

    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) != ESP_OK) {
        return false;
    }

    httpd_uri_t root_uri = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = root_get_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &root_uri);

    httpd_uri_t login_uri = {
        .uri       = "/api/login",
        .method    = HTTP_POST,
        .handler   = login_post_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &login_uri);

    httpd_uri_t favicon_uri = {
        .uri       = "/favicon.ico",
        .method    = HTTP_GET,
        .handler   = favicon_get_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &favicon_uri);

    httpd_uri_t ota_get_uri = {
        .uri       = "/update",
        .method    = HTTP_GET,
        .handler   = ota_get_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &ota_get_uri);

    httpd_uri_t ota_post_uri = {
        .uri       = "/update",
        .method    = HTTP_POST,
        .handler   = ota_post_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &ota_post_uri);

    httpd_uri_t ota_alias_get = {
        .uri       = "/ota",
        .method    = HTTP_GET,
        .handler   = ota_get_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &ota_alias_get);

    httpd_uri_t ota_alias_post = {
        .uri       = "/ota",
        .method    = HTTP_POST,
        .handler   = ota_post_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &ota_alias_post);

    httpd_uri_t cmd_uri = {
        .uri       = "/api/cmd",
        .method    = HTTP_GET,
        .handler   = cmd_get_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &cmd_uri);

    server_handle_ = (void*)server;
    return true;
}

void WebServerManager::stop() {
    if (server_handle_) {
        httpd_stop((httpd_handle_t)server_handle_);
        server_handle_ = nullptr;
    }
}

bool WebServerManager::is_running() {
    return server_handle_ != nullptr;
}

} // namespace eshell
