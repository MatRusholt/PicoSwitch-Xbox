#include <assert.h>
#include <stdio.h>
#include "routes.h"
#include "portal.h"

static int writes;
static bool save(uint8_t labels, uint8_t zone) {
    writes++;
    return labels == 1 && zone == 25;
}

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
    assert(check("GET /generate_204","Host: example.org\r\n")==PORTAL);
    assert(check("POST /reset",h)==INVALID && check("POST /confirm",h)==INVALID);
    assert(check("POST /wifi",h)==INVALID && check("POST /update",h)==INVALID);
    assert(!stage_route(&p,SAVE,1,25));
    assert(WIFI_MS==180000 && CONFIRM_MS==20000);
    p.wifi_left=WIFI_MS;
    assert(press(&p,6)==NONE);
    assert(!stage_route(&p,SAVE,1,33) && !stage_route(&p,SAVE,2,1));
    assert(stage_route(&p,SAVE,1,25));
    assert(!stage_route(&p,SAVE,0,10) && !stage_route(&p,OPEN_PAIR,0,0));
    assert(press(&p,5)==NONE && writes==0);
    advance(&p,40,false);
    assert(led_on(&p,40) && !led_on(&p,150) && led_on(&p,240));
    assert(press(&p,5)==CONFIRM);
    confirm_change(&p,save);
    assert(writes==1 && p.outcome==ACCEPTED && !p.pending.left);
    confirm_change(&p,save);
    assert(writes==1);
    assert(stage_route(&p,OPEN_PAIR,0,0) && !p.pair_left);
    advance(&p,CONFIRM_MS,false);
    assert(p.outcome==EXPIRED && !p.pair_left && press(&p,4)==NONE);
    advance(&p,40,true);
    assert(!stage_route(&p,OPEN_PAIR,0,0));
    advance(&p,40,false);
    assert(stage_route(&p,OPEN_PAIR,0,0));
    advance(&p,40,false);
    assert(press(&p,4)==CONFIRM);
    confirm_change(&p,save);
    assert(p.pair_left==PAIR_MS);
    assert(stage_route(&p,END_PAIR,0,0) && p.pair_left==PAIR_MS);
    advance(&p,40,false);
    assert(press(&p,4)==CONFIRM);
    confirm_change(&p,save);
    assert(!p.pair_left);
    assert(stage_route(&p,SAVE,1,24));
    advance(&p,40,false);
    assert(press(&p,4)==CONFIRM);
    confirm_change(&p,save);
    assert(writes==2 && p.outcome==FAILED);
    assert(stage_route(&p,SAVE,0,8));
    advance(&p,40,false);
    assert(press(&p,75)==WIFI);
    end_setup(&p);
    confirm_change(&p,save);
    assert(writes==2 && p.outcome==IDLE);
    p.wifi_left=2500;
    assert(stage_route(&p,OPEN_PAIR,0,0));
    advance(&p,2400,false);
    assert(press(&p,6)==NONE && !p.pending.left && !p.wifi_left);
    assert(press(&p,6)==PAIR);
    uint8_t q[64]={0x12,0x34,1,0,0,1,0,0,0,0,0,0,1,'a',0,0,1,0,1};
    assert(dns_reply(q,19,20)==0 && dns_reply(q,18,64)==0);
    assert(dns_reply(q,19,64)==35 && q[7]==1 && q[31]==192 && q[34]==1);
    assert(dns_reply(q,35,64)==0);
    q[2]=1; q[12]=0xc0;
    assert(dns_reply(q,19,64)==0);
    q[12]=1; q[16]=28;
    assert(dns_reply(q,19,64)==19 && q[7]==0);
    puts("PASS slots, physical confirmation, expiry, LED, timers, HTTP and DNS");
    return 0;
}
