#include "screen.h"
#include <string.h>
#include <stdio.h>
typedef struct { int w,h; const unsigned char *indices; const unsigned int *colors; } Sprite;
#include "art.inc"
unsigned int pixels[HEIGHT][WIDTH];
static const unsigned int paper=0xf5ecf9, lilac=0xc9acf0, gold=0xffdb91, mint=0x9cdbc6,
    muted=0xb9aecb, bg=0x151322, panel=0x201c32, edge=0x49415b, ink=0x2a263c;
typedef struct {int x,y,w,h;} Box;
static const Box actions[]={
    {0}, {29,138,562,300},{839,21,84,33},{934,21,118,33},{904,609,147,27},
    {637,149,191,35},{834,149,198,35},{906,199,36,25},{947,199,42,25},{994,199,38,25}
};
static Box bounds(int id) {
    if(id>=ROW_0 && id<=ROW_LAST)return (Box){636,240+69*(id-ROW_0),399,61};
    return actions[id];
}
int hit_test(const Screen *s,int x,int y){
    for(int id=BAKE;id<=ROW_LAST;id++){
        if((id>Q_MAX && id<ROW_0) || (s->upgrades && id>=Q_ONE && id<=Q_MAX))continue;
        Box b=bounds(id);if(x>=b.x && y>=b.y && x<b.x+b.w && y<b.y+b.h)return id;
    }
    return 0;
}
static void rect(int x,int y,int w,int h,unsigned int color){
    int right=x+w,bottom=y+h;if(x<0)x=0;if(y<0)y=0;if(right>WIDTH)right=WIDTH;if(bottom>HEIGHT)bottom=HEIGHT;
    for(int j=y;j<bottom;j++)for(int i=x;i<right;i++)pixels[j][i]=color;
}
static void box(Box b,unsigned int fill,unsigned int border){
    rect(b.x,b.y,b.w,b.h,border);rect(b.x+1,b.y+1,b.w-2,b.h-2,fill);
}
static void sprite(const Sprite *s,int x,int y,int w,int h){
    for(int j=0;j<h;j++){
        if((unsigned)(j+y)>=HEIGHT)continue;
        const unsigned char *row=s->indices+(j*s->h/h)*s->w;
        for(int i=0;i<w;i++){
            unsigned int c=s->colors[row[i*s->w/w]];
            if((c>>24) && (unsigned)(i+x)<WIDTH)pixels[y+j][x+i]=c&0xffffffu;
        }
    }
}
static int tw(const char *s,int h){return (int)strlen(s)*6*h/7;}
static void text(int x,int y,const char *s,int h,unsigned int color){
    int start=x;
    for(int i=0;s[i];i++){
        unsigned c=(unsigned char)s[i];if(c<32 || c>126)continue;
        int k=i*6;
        for(int row=0;row<7;row++){
            unsigned mask=letter_rows[(c-32)*7+row];
            for(int col=0;col<5;col++)if(mask&(16u>>col)){
                int left=(k+col)*h/7,top=row*h/7;
                rect(start+left,y+top,(k+col+1)*h/7-left,(row+1)*h/7-top,color);
            }
        }
    }
}
static void center(int mid,int y,const char *s,int h,unsigned int c){text(mid-tw(s,h)/2,y,s,h,c);}
static void right(int end,int y,const char *s,int h,unsigned int c){text(end-tw(s,h),y,s,h,c);}
static void control(const Screen *s,int id,const char *label,int selected){
    Box b=bounds(id);unsigned int fill=selected?0x473455:ink;
    if(s->hover==id)fill=0x41364e;
    box(b,fill,s->focus==id?gold:selected?0x80608f:edge);
    center(b.x+b.w/2,b.y+(b.h-12)/2,label,12,selected?0xf0cbff:paper);
}
static void star(int x,int y,int r){rect(x-r,y,2*r+1,2,gold);rect(x,y-r,2,2*r+1,gold);}
const void *sound_data(int purchase){return purchase?(const void*)wav_purchase:(const void*)wav_click;}

void draw_screen(const Game *g,const Screen *s,double now){
    char msg[180],a[48],b[48],name[64];double goal;int level=milestone(g->baked,name,&goal);
    rect(0,0,WIDTH,HEIGHT,bg);
    for(unsigned i=1;i<120;i++)rect((int)(i*347u%WIDTH),(int)(i*829u%HEIGHT),1,1,0x494255);
    rect(0,0,WIDTH,71,0x1d192b);rect(0,70,WIDTH,2,edge);
    sprite(&art_brand,25,10,53,49);text(90,21,"Cosmic Crumbs",27,gold);
    rect(700,35,6,6,s->auto_ok?mint:gold);text(715,32,s->auto_ok?"Autosave on":"Manual save",11,muted);
    control(s,SOUND,g->sound?"Sound on":"Muted",g->sound);control(s,SAVE,"Save game",0);
    box((Box){26,92,568,421},panel,edge);rect(27,93,566,44,0x292237);
    star(47,114,5);text(65,106,"Bakery orbit",18,paper);
    sprintf(msg,"LV. %02d",level);box((Box){506,102,72,23},0x3d2e49,0x605071);center(542,109,msg,10,lilac);
    sprite(&art_orbit,28,138,564,301);
    format_amount(a,g->cookies);int countSize=strlen(a)>9?24:35;
    center(310,156,a,countSize,0x635069);center(310,153,a,countSize,0xfff6e8);
    center(310,198,"COOKIES",11,muted);
    int size=146;if(s->hover==BAKE)size+=4;
    if(s->pulse_until>now)size-=7;
    sprite(&art_cookie,310-size/2,220-(size-146)/2,size,size);
    star(190,265,5);star(426,244,3);star(405,326,5);
    if(s->pulse_until+420>now){format_amount(a,boost(g->upgrades[0]));sprintf(msg,"+%s",a);text(370,243-(int)((s->pulse_until+420>now)?(520-(s->pulse_until+420-now))/24:0),msg,14,gold);}
    box((Box){237,392,146,25},0x2e2541,s->focus==BAKE?gold:0x685679);center(310,399,"Click to bake",12,paper);
    rect(28,439,564,1,edge);rect(307,453,1,44,edge);
    sprite(&art_cursor,42,451,39,39);text(91,455,"PER CLICK",10,muted);format_amount(a,boost(g->upgrades[0]));sprintf(msg,"+%s",a);text(91,475,msg,17,paper);
    box((Box){329,455,34,34},0x263839,0x465e59);text(340,462,"+",16,mint);
    text(379,455,"PER SECOND",10,muted);format_amount(a,production(g));text(379,475,a,17,paper);
    box((Box){26,528,568,73},panel,edge);box((Box){40,541,46,46},0x352a30,0x65503e);sprite(&art_trophy,42,542,42,42);
    text(101,539,"NEXT MILESTONE",10,gold);text(101,557,name,14,paper);format_amount(a,g->baked);format_amount(b,goal);
    sprintf(msg,"%s / %s",a,b);right(573,559,msg,10,muted);rect(101,581,472,5,edge);rect(101,581,(int)(472*(g->baked/goal)),5,gold);
    box((Box){616,92,438,509},panel,edge);rect(617,93,436,44,0x292237);
    sprite(&art_factory,627,96,33,33);text(668,106,"Supply shop",18,paper);
    control(s,PRODUCER_TAB,"Producers",!s->upgrades);control(s,UPGRADE_TAB,"Upgrades",s->upgrades);
    if(!s->upgrades){text(638,207,"BUY QUANTITY",10,muted);control(s,Q_ONE,"x1",s->quantity==1);control(s,Q_TEN,"x10",s->quantity==10);control(s,Q_MAX,"Max",s->quantity==0);}
    else{text(638,207,"EQUIPMENT UPGRADES",10,muted);int count=0;for(int i=0;i<PRODUCERS;i++)count+=g->upgrades[i];sprintf(msg,"%d bought",count);right(1032,207,msg,10,muted);}
    const Sprite *icons[]={&art_cursor,&art_bot,&art_oven,&art_factory,&art_mine};
    for(int i=0;i<PRODUCERS;i++){
        Box row=bounds(ROW_0+i);int tier=g->upgrades[i],need=threshold(tier);
        Offer q=s->upgrades?(Offer){1,upgrade_cost(g,i)}:quote(g,i,s->quantity);
        int unlocked=!s->upgrades || g->owned[i]>=need;
        int affordable=unlocked && q.count && q.cost<=g->cookies;
        box(row,(s->hover==ROW_0+i && affordable)?0x393047:ink,s->focus==ROW_0+i?gold:affordable?0x89714e:edge);
        box((Box){row.x+8,row.y+9,42,42},0x332c43,0x574965);sprite(icons[i],row.x+10,row.y+11,38,38);
        const char *title=s->upgrades?shop[i].upgrade:shop[i].name;
        text(row.x+60,row.y+11,title,13,paper);
        if(s->upgrades){
            sprintf(msg,"%dx %s%s",tier<2?2:4,"output",i==0?" + clicks":"");
            if(unlocked)sprintf(b,"Tier %d",tier+1);else sprintf(b,"Own %d",need);
        }else{
            format_amount(a,shop[i].rate*boost(tier));sprintf(msg,"+%s / sec each",a);sprintf(b,"%d owned",g->owned[i]);
        }
        int preview = !s->upgrades && (s->hover == ROW_0+i || s->focus == ROW_0+i);
        if (preview) {
            if (q.count == 0) strcpy(msg, "Cannot afford one yet");
            else {
                double seconds = payback_seconds(g, i, q);
                if (seconds < 0.1) strcpy(msg, "Payback < 0.1 s");
                else if (seconds < 100000) sprintf(msg, "Payback %.1f s", seconds);
                else sprintf(msg, "Payback %.2e s", seconds);
            }
        }
        text(row.x+60,row.y+36,msg,10,preview ? mint : muted);right(row.x+row.w-11,row.y+37,b,10,muted);
        format_amount(a,q.cost);
        if(!s->upgrades && !s->quantity && q.count>1)sprintf(msg,"%dx %s",q.count,a);else strcpy(msg,a);
        int priceSize=tw(title,13)+tw(msg,12)>285?9:12;
        right(row.x+row.w-11,row.y+12,msg,priceSize,gold);
        sprite(&art_cookie,row.x+row.w-tw(msg,priceSize)-27,row.y+9,14,14);
    }
    if(s->notice_until>now)text(29,622,s->notice,10,gold);
    else text(29,622,"Space to bake  /  Tab to navigate",10,muted);
    control(s,STATS,"Bakery stats",0);
}
