#include <stdio.h>
#include <pico/cyw43_arch.h>
#include <lwip/tcp.h>
#include "setup.h"
#include "dhcpserver.h"
#include "routes.h"

#define HEADERS "Cache-Control: no-store\r\nConnection: close\r\nX-Frame-Options: DENY\r\n"
static const char page[] = "HTTP/1.1 200 OK\r\n" HEADERS "Content-Type: text/html; charset=utf-8\r\n\r\n"
#include "web.inc"
;
_Static_assert(sizeof(page) < TCP_SND_BUF, "page exceeds lwIP send buffer");
static Players *state;
static dhcp_server_t dhcp;
static struct tcp_pcb *listener;
typedef struct {
    struct tcp_pcb *pcb;
    size_t used;
    char request[1536];
} Client;
static Client clients[3];

static int status(char *buf, size_t cap) {
    int pos = snprintf(buf, cap, "HTTP/1.1 200 OK\r\n" HEADERS "Content-Type: application/json\r\n\r\n"
        "{\"wifi\":%u,\"pair\":%u,\"labels\":%d,\"zone\":%d,\"pads\":[",
        (unsigned)((state->wifi_left+999)/1000), (unsigned)((state->pair_left+999)/1000),
        state->cfg.labels, state->cfg.zone);
    for (int i = 0; i < PLAYERS; i++) {
        if (pos < 0 || (size_t)pos >= cap) return -1;
        SwitchOutReport r = output(state, i);
        int n = snprintf(buf+pos, cap-pos, "%s[%d,%d,%d,%d,%d,%d,%d,%d]",
            i ? "," : "", state->owner[i] ? 2 : known(&state->cfg,i) ? 1 : 0,
            r.buttons, r.hat, r.lx, r.ly, r.rx, r.ry, state->pad[i].battery);
        if (n < 0) return -1;
        pos += n;
    }
    if (pos < 0 || (size_t)pos+2 > cap) return -1;
    memcpy(buf+pos, "]}", 2);
    return pos+2;
}

static err_t finish(Client *c, bool abort_now) {
    struct tcp_pcb *pcb = c->pcb;
    c->pcb = NULL;
    tcp_arg(pcb, NULL);
    tcp_err(pcb, NULL);
    tcp_recv(pcb, NULL);
    tcp_poll(pcb, NULL, 0);
    if (!abort_now && tcp_close(pcb) == ERR_OK) return ERR_OK;
    tcp_abort(pcb);
    return ERR_ABRT;
}

static void failed(void *arg, err_t err) { ((Client *)arg)->pcb = NULL; }
static err_t timeout(void *arg, struct tcp_pcb *pcb) { return finish(arg, true); }

static err_t receive(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    Client *c = arg;
    if (!p) return finish(c, false);
    size_t n = p->tot_len;
    bool ok = err == ERR_OK && n < sizeof(c->request)-c->used &&
        pbuf_copy_partial(p, c->request+c->used, n, 0) == n;
    tcp_recved(pcb, n);
    pbuf_free(p);
    if (!ok) return finish(c, true);
    c->used += n;
    c->request[c->used] = 0;
    if (!strstr(c->request, "\r\n\r\n")) return ERR_OK;

    uint8_t labels, zone;
    enum Route r = route(c->request, &labels, &zone);
    if (r == OPEN_PAIR) state->pair_left = PAIR_MS;
    if (r == END_PAIR) state->pair_left = 0;
    if (r == SAVE && !apply_options(labels, zone)) r = INVALID;
    err_t sent;
    if (r == PAGE) {
        sent = tcp_write(pcb, page, sizeof(page)-1, 0);
    } else if (r == INVALID) {
        static const char error[] = "HTTP/1.1 400 Bad Request\r\n" HEADERS "\r\n";
        sent = tcp_write(pcb, error, sizeof(error)-1, 0);
    } else {
        int size = status(c->request, sizeof(c->request));
        sent = size < 0 ? ERR_BUF : tcp_write(pcb, c->request, size, TCP_WRITE_FLAG_COPY);
    }
    return finish(c, sent != ERR_OK);
}

static err_t accept_client(void *arg, struct tcp_pcb *pcb, err_t err) {
    if (!pcb || err != ERR_OK) return ERR_VAL;
    for (unsigned i = 0; i < sizeof(clients)/sizeof(*clients); i++) {
        Client *c = &clients[i];
        if (c->pcb) continue;
        c->pcb = pcb;
        c->used = 0;
        tcp_arg(pcb, c);
        tcp_recv(pcb, receive);
        tcp_err(pcb, failed);
        tcp_poll(pcb, timeout, 8);
        return ERR_OK;
    }
    tcp_abort(pcb);
    return ERR_ABRT;
}

void web_stop(void) {
    if (listener) tcp_close(listener);
    listener = NULL;
    for (unsigned i = 0; i < sizeof(clients)/sizeof(*clients); i++)
        if (clients[i].pcb) finish(&clients[i], true);
    dhcp_server_deinit(&dhcp);
    cyw43_arch_disable_ap_mode();
    cyw43_cb_tcpip_deinit(&cyw43_state, CYW43_ITF_AP);
    state = NULL;
}

bool web_start(Players *players) {
    state = players;
    cyw43_arch_enable_ap_mode("PicoSwitch", players->cfg.key, CYW43_AUTH_WPA2_AES_PSK);
    if (!(cyw43_state.itf_state & (1u << CYW43_ITF_AP))) return false;
    ip_addr_t ip, mask;
    IP4_ADDR(&ip, 192,168,4,1);
    IP4_ADDR(&mask, 255,255,255,0);
    dhcp_server_init(&dhcp, &ip, &mask);
    struct tcp_pcb *pcb = tcp_new();
    if (dhcp.udp && pcb && tcp_bind(pcb, &ip, 80) == ERR_OK) listener = tcp_listen(pcb);
    if (!listener) {
        if (pcb) tcp_abort(pcb);
        web_stop();
        return false;
    }
    tcp_accept(listener, accept_client);
    return true;
}
