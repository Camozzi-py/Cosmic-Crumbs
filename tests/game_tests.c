#include "../src/game.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static void buy_and_unlock(void){
    Game g={0};g.at=1000;
    assert(!purchase(&g,0,1,0) && !purchase(&g,0,1,1));
    for(int i=0;i<15;i++)bake(&g);
    assert(purchase(&g,0,1,0)==1 && g.cookies==0 && production(&g)==1);
    assert(upgrade_cost(&g,0)==38);
    settle(&g,39000);assert(purchase(&g,0,1,1));
    assert(production(&g)==2 && boost(g.upgrades[0])==2);
    bake(&g);assert(g.cookies==2);
    assert(settle(&g,39000+9*3600000.0)==57600);
    assert(g.cookies==57602);
    assert(settle(&g,g.at)==0);
    char json[SAVE_CAPACITY];Game copy={0};encode_save(&g,json);
    assert(decode_save(json,g.at,&copy));
    assert(copy.cookies==g.cookies && copy.baked==g.baked && copy.at==g.at && copy.clicks==g.clicks);
    assert(copy.owned[0]==1 && copy.upgrades[0]==1);
}
static void bulk_and_tiers(void){
    for(int i=0;i<PRODUCERS;i++){
        Game a={0};a.cookies=a.baked=1e8;Game b=a;
        assert(purchase(&a,i,10,0)==10);
        for(int k=0;k<10;k++)assert(purchase(&b,i,1,0)==1);
        assert(a.cookies==b.cookies && a.owned[i]==b.owned[i]);
        for(int j=0;j<3;j++)assert(purchase(&a,i,1,1));
        assert(!purchase(&a,i,1,1));
        assert(production(&a)==shop[i].rate*10.*16);
        Offer max=quote(&b,i,0);assert(max.count>0);
        assert(purchase(&b,i,0,0)==max.count);assert(!purchase(&b,i,1,0));
    }
}
static void save_edges(void){
    const char *json="{\"sound\":true,\"at\":2000,\"cookies\":2.4e2,\"baked\":350,\"clicks\":10,\"owned\":[5,0,0,0,0],\"upgrades\":[2,0,0,0,0],\"version\":1}";
    Game x={0};assert(decode_save(json,1000,&x) && x.cookies==240 && x.at==1000 && x.sound);
    char buf[SAVE_CAPACITY];Game before=x;
    for(size_t k=0;k<strlen(json);k++){memcpy(buf,json,k);buf[k]=0;assert(!decode_save(buf,1000,&x));}
    assert(x.cookies==before.cookies && x.at==before.at);
    x.cookies=x.baked=100000;char name[64];double goal;
    assert(milestone(50,name,&goal)==2 && goal==250 && !strcmp(name,"Busy Kitchen"));
    assert(milestone(1e8,name,&goal)==10 && goal==1e9);
    x.at=1234;x.sound=0;encode_save(&x,buf);assert(decode_save(buf,2000,&before));
    x.upgrades[2]=9;encode_save(&x,buf);assert(!decode_save(buf,2000,&before));
    const char *bad[]={"{","{}","null","[]","{\"version\":NaN}","{\"version\":01}"};
    for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(!decode_save(bad[i],0,&x));
}
static void payback_tests(void) {
    Game g = {0};
    g.owned[0] = 10;
    Offer next = quote(&g, 0, 1);
    assert(next.cost == 61);
    assert(payback_seconds(&g, 0, next) == 61);
    g.upgrades[0] = 1;
    assert(payback_seconds(&g, 0, next) == 30.5);
    Offer batch = quote(&g, 0, 10);
    assert(payback_seconds(&g, 0, batch) == batch.cost / 20);
    g.cookies = batch.cost;
    assert(payback_seconds(&g, 0, quote(&g, 0, 0)) == batch.cost / 20);
}
int main(void){buy_and_unlock();bulk_and_tiers();save_edges();payback_tests();puts("Cosmic Crumbs progression, save and payback tests passed.");return 0;}
