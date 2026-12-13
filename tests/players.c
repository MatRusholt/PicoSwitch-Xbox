#include <assert.h>
#include <stdio.h>
#include "routes.h"

#ifdef TEST_M0
#undef assert
#define assert(cond) do { if (!(cond)) return __LINE__; } while (0)
#define puts(msg) ((void)0)
#endif

static enum Action press(Players *p, int ticks) {
    for (int i = 0; i < ticks; i++) assert(advance(p,40,true) == NONE);
    return advance(p,40,false);
}

static enum Route check(const char *first, const char *headers) {
    char buf[500];
    strcpy(buf,first);
    strcat(buf," HTTP/1.1\r\n");
    strcat(buf,headers);
    strcat(buf,"\r\n");
    uint8_t labels, zone;
    enum Route r = route(buf,&labels,&zone);
    if (r == SAVE) assert(labels == 1 && zone == 32);
    return r;
}

int main(void) {
    Players p = {.cfg={.version=2,.key="0123456789abcdef",.zone=10}};
    uint8_t a[6]={1}, b[6]={2}, c[6]={3}, empty[6]={0};
    assert(valid_settings(&p.cfg));
    p.cfg.zone = 33;
    assert(!valid_settings(&p.cfg));
    p.cfg.zone = 10;
    assert(choose_slot(&p,a) == -1);
    p.pair_left = PAIR_MS;
    assert(choose_slot(&p,empty) == -1 && choose_slot(&p,a) == 0);
    memcpy(p.cfg.addr[0],a,6);
    assert(choose_slot(&p,b) == 1);
    memcpy(p.cfg.addr[1],b,6);
    Settings saved = p.cfg;
    memcpy(p.cfg.addr[2],a,6);
    assert(!valid_settings(&p.cfg));
    p = (Players){.cfg=saved};
    assert(choose_slot(&p,b) == 1 && choose_slot(&p,a) == 0 && choose_slot(&p,c) == -1);
    p.owner[1]=b; p.owner[0]=a;
    assert(find_pad(&p,a)==0 && find_pad(&p,b)==1 && find_pad(&p,c)==-1);
    assert(led_on(&p,80) && !led_on(&p,300) && led_on(&p,450) && !led_on(&p,820));
    p.pad[0]=(Pad){.buttons=SWITCH_MASK_A|SWITCH_MASK_X|SWITCH_MASK_L,.axes={-512,-12,16,511}};
    p.pad[1]=(Pad){.buttons=SWITCH_MASK_B|SWITCH_MASK_Y};
    SwitchOutReport r=output(&p,0);
    assert(r.buttons==(SWITCH_MASK_B|SWITCH_MASK_Y|SWITCH_MASK_L));
    assert(r.lx==0 && r.ly==128 && r.rx==128 && r.ry==255 && r.vendor==0);
    assert(output(&p,1).buttons==(SWITCH_MASK_A|SWITCH_MASK_X));
    p.cfg.labels=1;
    p.cfg.zone=0;
    assert(output(&p,0).buttons==p.pad[0].buttons && output(&p,0).rx==132);
    release_pad(&p,0);
    r=output(&p,0);
    assert(r.buttons==0 && r.hat==8 && r.lx==128 && r.ly==128 && r.rx==128 && r.ry==128);
    assert(output(&p,1).buttons==p.pad[1].buttons && choose_slot(&p,a)==0);
    assert(!led_on(&p,450));
    p.pair_left=PAIR_MS;
    p.wifi_left=WIFI_MS;
    advance(&p,PAIR_MS,false);
    assert(!p.pair_left && p.wifi_left==WIFI_MS-PAIR_MS);
    advance(&p,UINT32_MAX,false);
    assert(!p.wifi_left);
    assert(press(&p,1)==NONE && press(&p,5)==PAIR && press(&p,75)==WIFI);
    assert(press(&p,200)==NONE && press(&p,249)==NONE && press(&p,250)==RESET);
    const char *h="Host: 192.168.4.1\r\nOrigin: http://192.168.4.1\r\nX-Pico: 1\r\n";
    assert(check("GET /",h)==PAGE && check("GET /status",h)==STATUS);
    assert(check("POST /save/1/32",h)==SAVE && check("POST /pair",h)==OPEN_PAIR);
    assert(check("POST /close","host: 192.168.4.1\r\norigin: http://192.168.4.1\r\nx-pico: 1\r\n")==END_PAIR);
    assert(check("GET /pair",h)==INVALID && check("POST /save/0/33",h)==INVALID);
    assert(check("POST /save/2/0",h)==INVALID && check("POST /save/1/00x",h)==INVALID);
    assert(check("POST /pair","Host: 192.168.4.1\r\n")==INVALID);
    assert(check("POST /pair","Host: 192.168.4.1\r\nOrigin: http://example.org\r\nX-Pico: 1\r\n")==INVALID);
    assert(check("GET /status","Host: example.org\r\n")==INVALID);
    puts("PASS slots, reconnect order, reports, layout, axes, LED, holds, timers and HTTP routes");
    return 0;
}
