#include "game.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
/* Version 1 shares the browser game's JSON vocabulary. Validate into a temporary
   state so a failed import cannot partially replace a running bakery. */
static void space(const char **p) { while(**p && strchr(" \t\r\n",**p)) (*p)++; }
static int take(const char **p,char c) {space(p);if(**p!=c)return 0;(*p)++;return 1;}
static int digit(char c) {return c>='0' && c<='9';}
static int number(const char **p,double *out) {
    space(p);const char *s=*p,*end=s;char *parsed;
    if(*end=='-')end++;
    if(*end=='0')end++;
    else {if(!digit(*end))return 0;while(digit(*end))end++;}
    if(*end=='.'){end++;if(!digit(*end))return 0;while(digit(*end))end++;}
    if(*end=='e'||*end=='E'){end++;if(*end=='+'||*end=='-')end++;if(!digit(*end))return 0;while(digit(*end))end++;}
    double v=strtod(s,&parsed);
    if(parsed!=end || !(v>=0 && v<=COOKIE_LIMIT))return 0;
    *p=end;*out=v;return 1;
}
static int counts(const char **p,int dst[PRODUCERS]) {
    if(!take(p,'['))return 0;
    for(int i=0;i<PRODUCERS;i++){
        double v;if((i && !take(p,',')) || !number(p,&v) || v>5000 || floor(v)!=v)return 0;
        dst[i]=(int)v;
    }
    return take(p,']');
}
int decode_save(const char *p,double now,Game *out) {
    static const char *keys[]={"version","cookies","baked","clicks","owned","upgrades","sound","at"};
    Game g={0};unsigned seen=0; double version=0;
    if(!take(&p,'{'))return 0;
    for(int field=0;field<8;field++){
        if((field && !take(&p,',')) || !take(&p,'"'))return 0;
        const char *end=strchr(p,'"');if(!end)return 0;
        int k=0;for(;k<8;k++)if((size_t)(end-p)==strlen(keys[k]) && !strncmp(p,keys[k],(size_t)(end-p)))break;
        if(k==8 || (seen&(1u<<k)))return 0;
        seen|=1u<<k;p=end+1;if(!take(&p,':'))return 0;space(&p);
        if(k==4 || k==5){if(!counts(&p,k==4?g.owned:g.upgrades))return 0;}
        else if(k==6){
            if(!strncmp(p,"true",4)){g.sound=1;p+=4;}
            else if(!strncmp(p,"false",5))p+=5;
            else return 0;
        }else{
            double *v=k==0?&version:k==1?&g.cookies:k==2?&g.baked:k==3?&g.clicks:&g.at;
            if(!number(&p,v))return 0;
        }
    }
    if(!take(&p,'}'))return 0;
    space(&p);
    if(*p || version!=1 || g.cookies>g.baked || floor(g.clicks)!=g.clicks || g.clicks>9007199254740991.0 ||
       floor(g.at)!=g.at || g.at>9007199254740991.0)return 0;
    for(int i=0;i<PRODUCERS;i++)if(g.upgrades[i] && threshold(g.upgrades[i]-1)>g.owned[i])return 0;
    if(!isfinite(production(&g)))return 0;
    if(g.at>now)g.at=now;
    *out=g;return 1;
}
int encode_save(const Game *g,char out[SAVE_CAPACITY]) {
    const int *o=g->owned,*u=g->upgrades;
    return sprintf(out,"{\n  \"version\": 1,\n  \"cookies\": %.17g,\n  \"baked\": %.17g,\n  \"clicks\": %.0f,\n"
        "  \"owned\": [%d,%d,%d,%d,%d],\n  \"upgrades\": [%d,%d,%d,%d,%d],\n  \"sound\": %s,\n  \"at\": %.0f\n}\n",
        g->cookies,g->baked,g->clicks,o[0],o[1],o[2],o[3],o[4],u[0],u[1],u[2],u[3],u[4],g->sound?"true":"false",g->at);
}
