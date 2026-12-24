#include "game.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const Producer shop[PRODUCERS] = {
    {"Auto Clicker","Precision Pointers",15,1}, {"Baker Bot","Servo Whisks",100,6},
    {"Orbital Oven","Plasma Coils",1100,40}, {"Cookie Factory","Parallel Lines",12000,260},
    {"Lunar Mine","Chocolate Veins",130000,1600}
};
int threshold(int tier) { return tier==0 ? 1 : tier==1 ? 5 : (tier-1)*10; }
double boost(int tier) { return tier<2 ? (double)(1<<tier) : 4.0*pow(4.0,tier-2); }
double production(const Game *g) {
    double rate=0;
    for (int i=0;i<PRODUCERS;i++) rate += shop[i].rate * (double)g->owned[i] * boost(g->upgrades[i]);
    return rate;
}
static void earn(Game *g,double amount) {
    g->cookies += amount; if(g->cookies>COOKIE_LIMIT) g->cookies=COOKIE_LIMIT;
    g->baked += amount; if(g->baked>COOKIE_LIMIT) g->baked=COOKIE_LIMIT;
}
double settle(Game *g,double now) {
    double ms=now-g->at;
    if(ms<=0) return 0;
    if(ms>28800000.0) ms=28800000.0;
    double earned=production(g)*(ms/1000.0);
    earn(g,earned); g->at=now; return earned;
}
void bake(Game *g) {
    earn(g,boost(g->upgrades[0]));
    if(g->clicks<9007199254740991.0) g->clicks++;
}
static double price(int slot,int owned) { return ceil(shop[slot].cost*pow(1.15,owned)); }
Offer quote(const Game *g,int slot,int quantity) {
    Offer q={0,0}; int max=quantity==0;
    int limit=max ? 5000-g->owned[slot] : quantity;
    for(int n=0;n<limit;n++) {
        double next=price(slot,g->owned[slot]+n);
        if(max && next+q.cost>g->cookies) break;
        q.cost+=next; q.count++;
    }
    if(!q.count) q.cost=price(slot,g->owned[slot]);
    return q;
}
double payback_seconds(const Game *g, int slot, Offer offer) {
    if (offer.count == 0) return INFINITY;
    double unit_rate = shop[slot].rate * boost(g->upgrades[slot]);
    double added_rate = offer.count * unit_rate;
    return offer.cost / added_rate;
}
double upgrade_cost(const Game *g,int slot) {
    return ceil(shop[slot].cost*2.5*pow(1.15,threshold(g->upgrades[slot])-1));
}
int purchase(Game *g,int slot,int quantity,int upgrade) {
    if(slot<0 || slot>=PRODUCERS || (quantity!=0 && quantity!=1 && quantity!=10)) return 0;
    if(upgrade) {
        double cost=upgrade_cost(g,slot);
        if(g->owned[slot]<threshold(g->upgrades[slot]) || cost>g->cookies) return 0;
        g->cookies-=cost;g->upgrades[slot]++;return 1;
    }
    Offer q=quote(g,slot,quantity);
    if(!q.count || q.cost>g->cookies || q.count>5000-g->owned[slot]) return 0;
    g->cookies-=q.cost;g->owned[slot]+=q.count;return q.count;
}
int milestone(double total,char *name,double *goal) {
    static const double goals[]={50,250,1000,5000,25000,100000,1e6,1e7,1e8};
    static const char *names[]={"First Batch","Busy Kitchen","Rising Dough","Into Orbit","Crumb Belt","Lunar Bakery","Million-Cookie Club","Stellar Harvest","Galactic Bakery"};
    for(int i=0;i<9;i++) if(total<goals[i]) { strcpy(name,names[i]);*goal=goals[i];return i+1; }
    int exponent=(int)floor(log10(total))+1;
    sprintf(name,"Deep Space %d",exponent-8);*goal=pow(10.0,exponent);return exponent+1;
}
/* out needs at least 48 bytes. Large late-game values use scientific notation. */
void format_amount(char *out,double n) {
    static const char *suffix[]={"","K","M","B","T","Qa","Qi","Sx","Sp","Oc","No","Dc"};
    if(!(n<=1e300)){strcpy(out,"MAX");return;}
    if(n<1000){sprintf(out,"%.0f",floor(n));return;}
    int group=(int)floor(log10(n)/3);
    if(group>=12){sprintf(out,"%.1e",n);return;}
    double value=floor(n/pow(1000.0,group)*10)/10;
    if(value==floor(value) || value>=100) sprintf(out,"%.0f%s",floor(value),suffix[group]);
    else sprintf(out,"%.1f%s",value,suffix[group]);
}
