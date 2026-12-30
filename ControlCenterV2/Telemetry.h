#pragma once

#include <atomic>
#include <esp_http_server.h>
#include <esp_random.h>

namespace telemetry {
constexpr size_t clients = 4;
httpd_handle_t server = nullptr;
char token[33];
char snapshot[512];
std::atomic<bool> pending{false};

// Only the HTTP server task accesses WebSocket session state.
esp_err_t receive(httpd_req_t* req) {
  if (req->method == HTTP_GET) return ESP_OK;
  uint8_t input[32];
  httpd_ws_frame_t frame{};
  frame.payload = input;
  if (req->sess_ctx || httpd_ws_recv_frame(req, &frame, sizeof(input)) != ESP_OK ||
      frame.type != HTTPD_WS_TYPE_TEXT || frame.len != sizeof(input) ||
      memcmp(input, token, sizeof(input)) != 0) return ESP_FAIL;

  req->sess_ctx = token;
  req->free_ctx = [](void*) {};  // Static marker, owned by this module.
  return ESP_OK;
}

void broadcast(void* context) {
  httpd_handle_t handle = context;
  int sockets[clients];
  size_t count = clients;
  if (httpd_get_client_list(handle, &count, sockets) == ESP_OK) {
    httpd_ws_frame_t frame{};
    frame.type = HTTPD_WS_TYPE_TEXT;
    frame.payload = reinterpret_cast<uint8_t*>(snapshot);
    frame.len = strlen(snapshot);
    for (size_t i = 0; i < count; ++i) {
      int fd = sockets[i];
      if (httpd_ws_get_fd_info(handle, fd) != HTTPD_WS_CLIENT_WEBSOCKET ||
          httpd_sess_get_ctx(handle, fd) != token) continue;
      if (httpd_ws_send_frame_async(handle, fd, &frame) != ESP_OK)
        httpd_sess_trigger_close(handle, fd);
    }
  }
  pending.store(false);
}

void start() {
  if (server) return;
  for (int i = 0; i < 32; i += 8)
    snprintf(token + i, 9, "%08lx", (unsigned long)esp_random());

  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 81;
  config.max_open_sockets = clients;
  config.lru_purge_enable = true;
  config.send_wait_timeout = 1;
  config.recv_wait_timeout = 2;
  if (httpd_start(&server, &config) != ESP_OK) {
    server = nullptr;
    return;
  }
  httpd_uri_t route{};
  route.uri = "/ws";
  route.method = HTTP_GET;
  route.handler = receive;
  route.is_websocket = true;
  if (httpd_register_uri_handler(server, &route) != ESP_OK) {
    httpd_stop(server);
    server = nullptr;
  }
}

void stop() {
  if (server) httpd_stop(server);
  server = nullptr;
  pending.store(false);
}

void sendToken() {
  if (!panelAuth()) return;
  panel.sendHeader("Cache-Control", "no-store");
  if (!server) panel.send(503, "text/plain", "Stream unavailable");
  else panel.send(200, "text/plain", token);
}

// Capture on the Arduino loop task. Skip a tick if the last send is busy.
void tick() {
  static unsigned long last = 0;
  if (!server || millis() - last < 1000 || pending.exchange(true)) return;
  last = millis();
  formatStatus(snapshot, sizeof(snapshot));
  if (httpd_queue_work(server, broadcast, server) != ESP_OK) pending.store(false);
}
}
