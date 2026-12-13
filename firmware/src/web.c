#include <stdio.h>
#include <pico/cyw43_arch.h>
#include <lwip/tcp.h>
#include <lwip/udp.h>
#include <lwip/etharp.h>
#include "portal.h"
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
static struct udp_pcb *dns;

// Only admit the single phone holding the DHCP lease for this AP session.
// This is a convenience limit, not a substitute for encrypted Wi-Fi.
static bool leased_phone(const ip_addr_t *addr) {
    struct eth_addr *mac;
    const ip4_addr_t *cached;
    ip_addr_t phone;
    IP4_ADDR(&phone, 192,168,4,DHCPS_BASE_IP);
    return ip_addr_cmp(addr, &phone) &&
        etharp_find_addr(&cyw43_state.netif[CYW43_ITF_AP], addr, &mac, &cached) >= 0 &&
        !memcmp(mac->addr, dhcp.lease[0].mac, 6);
}

static void resolve(void *arg, struct udp_pcb *pcb, struct pbuf *p,
                    const ip_addr_t *addr, u16_t port) {
    uint8_t buf[512];
    if (p->tot_len <= sizeof(buf) && leased_phone(addr)) {
        size_t n = pbuf_copy_partial(p, buf, p->tot_len, 0);
        size_t len = dns_reply(buf, n, sizeof(buf));
        if (len) {
            struct pbuf *reply = pbuf_alloc(PBUF_TRANSPORT, len, PBUF_RAM);
            if (reply) {
                if (pbuf_take(reply, buf, len) == ERR_OK) udp_sendto(pcb, reply, addr, port);
                pbuf_free(reply);
            }
        }
    }
    pbuf_free(p);
}
typedef struct {
    struct tcp_pcb *pcb;
    size_t used;
    char request[1536];
} Client;
static Client clients[3];

static int status(char *buf, size_t cap) {
    int pos = snprintf(buf, cap, "HTTP/1.1 200 OK\r\n" HEADERS "Content-Type: application/json\r\n\r\n"
        "{\"wifi\":%u,\"pair\":%u,\"labels\":%d,\"zone\":%d,"
        "\"pending\":%d,\"left\":%u,\"layoutRequest\":%d,\"zoneRequest\":%d,\"result\":%d,\"pads\":[",
        (unsigned)((state->wifi_left+999)/1000), (unsigned)((state->pair_left+999)/1000),
        state->cfg.labels, state->cfg.zone, state->pending.change,
        (unsigned)((state->pending.left+999)/1000), state->pending.labels,
        state->pending.zone, state->outcome);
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

    if (!leased_phone(&pcb->remote_ip)) return finish(c, true);
    uint8_t labels = 0, zone = 0;
    enum Route r = route(c->request, &labels, &zone);
    if (r == PAGE) radio_stage("page");
    if (r == STATUS) radio_stage("live");
    if (r == PORTAL) radio_stage("portal");
    bool edit = r == SAVE || r == OPEN_PAIR || r == END_PAIR;
    err_t sent;
    if (edit && !stage_route(state, r, labels, zone)) {
        static const char busy[] = "HTTP/1.1 409 Conflict\r\n" HEADERS "\r\n";
        sent = tcp_write(pcb, busy, sizeof(busy)-1, 0);
    } else if (r == PORTAL) {
        static const char redirect[] = "HTTP/1.1 302 Found\r\n" HEADERS
            "Location: http://192.168.4.1/\r\nContent-Length: 0\r\n\r\n";
        sent = tcp_write(pcb, redirect, sizeof(redirect)-1, 0);
    } else if (r == PAGE) {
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
    if (dns) udp_remove(dns);
    dns = NULL;
    dhcp_server_deinit(&dhcp);
    cyw43_arch_disable_ap_mode();
    cyw43_cb_tcpip_deinit(&cyw43_state, CYW43_ITF_AP);
    state = NULL;
}

bool web_start(Players *players) {
    state = players;
    radio_stage("starting AP");
    cyw43_arch_enable_ap_mode("PicoSwitch Setup", NULL, CYW43_AUTH_OPEN);
    if (!(cyw43_state.itf_state & (1u << CYW43_ITF_AP))) {
        radio_stage("no AP interface");
        return false;
    }
    radio_stage("association limit");
    // Ask CYW43 for one association. Independently enforce one lease at HTTP and DNS.
    uint8_t limit[13] = "maxassoc\0\1\0\0\0";
    cyw43_ioctl(&cyw43_state, CYW43_IOCTL_SET_VAR, sizeof(limit), limit, CYW43_ITF_STA);
    ip_addr_t ip, mask;
    IP4_ADDR(&ip, 192,168,4,1);
    IP4_ADDR(&mask, 255,255,255,0);
    radio_stage("DHCP");
    dhcp_server_init(&dhcp, &ip, &mask);
    struct tcp_pcb *pcb = tcp_new();
    if (dhcp.udp && pcb && tcp_bind(pcb, &ip, 80) == ERR_OK) listener = tcp_listen(pcb);
    if (!listener) {
        radio_stage(!dhcp.udp ? "DHCP failed" : "HTTP bind failed");
        if (pcb) tcp_abort(pcb);
        web_stop();
        return false;
    }
    dns = udp_new();
    if (dns && udp_bind(dns, &ip, 53) == ERR_OK) udp_recv(dns, resolve, NULL);
    tcp_accept(listener, accept_client);
    radio_stage("listening");
    return true;
}
