/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BYTE_ENGINE_H
#define BYTE_ENGINE_H
#include <stdint.h>
#define BYTE_MAGIC 0x42595445u
#define BYTE_VERSION 1
#define MAX_CATCHUP (31u*24u*60u)
enum { EGG,TADPOLE,LEGS,FROGLET,ADULT,DEPARTED };
enum { NEED_FOOD=1, NEED_FUN=2, NEED_WASH=4, NEED_MED=8, NEED_LIGHT=16, NEED_PRAISE=32 };
enum { MSG_OK, MSG_ASLEEP, MSG_FULL, MSG_NOT_SICK, MSG_NOT_PRAYING, MSG_NOT_HUNGRY, MSG_EMPTY, MSG_TOO_YOUNG, MSG_LEFT };
typedef struct {
 uint32_t magic,version,sequence,last_minute,age,stage_since,rng,generation,stage,form,discovered,hunger,mood,power,praise,waste,sick,sleep,light,prayer,praise_wait,last_prayer,last_hunger,last_mood,last_power,last_waste,neglected,illness_age,care_misses,care_actions,last_attention,missed_mask,attention,candy,best_score,games,wins,condition,retired,checksum;
} Pet;
static const uint32_t stage_duration[]={5,60,24*60,2*24*60,0,0};
static uint32_t cap(uint32_t v,uint32_t m){return v>m?m:v;}
static uint32_t dec(uint32_t x,uint32_t y){return x>y?x-y:0;}
/* Old version left this reserved word zero. A tagged packed pair preserves
   the exact 160-byte schema and existing checksum layout. */
#define CONDITION_TAG 0x42000000u
static unsigned nutrition(const Pet*p){return (p->condition&0xffff0000u)==CONDITION_TAG?(unsigned)((p->condition>>8)&255u):50u;}
static unsigned reserve(const Pet*p){return (p->condition&0xffff0000u)==CONDITION_TAG?(unsigned)(p->condition&255u):50u;}
static void set_condition(Pet*p,unsigned n,unsigned w){
    p->condition=CONDITION_TAG|(cap(n,100)<<8)|cap(w,100);
}
static void migrate_condition(Pet*p){set_condition(p,nutrition(p),reserve(p));}
static uint32_t random_pet(Pet *p){p->rng^=p->rng<<13;p->rng^=p->rng>>17;p->rng^=p->rng<<5;return p->rng;}
static uint32_t checksum_pet(const Pet *p){
 const unsigned char *a=(const unsigned char*)p;uint32_t h=2166136261u;
 for(unsigned i=0;i<sizeof(*p)-sizeof(p->checksum);i++) h=(h^a[i])*16777619u;
 return h;
}
static int valid_pet(const Pet *p){return p->magic==BYTE_MAGIC&&p->version==BYTE_VERSION&&p->stage<=DEPARTED&&p->form<4&&p->hunger<=4&&p->mood<=4&&p->power<=100&&p->praise<=100&&p->waste<=4&&p->sick<=3&&(p->condition<=1u||((p->condition&0xffff0000u)==CONDITION_TAG&&nutrition(p)<=100&&reserve(p)<=100))&&p->checksum==checksum_pet(p);}
static void init_pet(Pet *p,uint32_t minute,uint32_t generation,uint32_t discovered){
 *p=(Pet){0};p->magic=BYTE_MAGIC;p->version=BYTE_VERSION;p->last_minute=minute;p->rng=0x81251a31u^minute^(generation*177u);if(!p->rng)p->rng=1;
 p->generation=generation?generation:1;p->discovered=discovered;p->light=1;p->hunger=4;p->mood=4;p->power=20;set_condition(p,50,50);
}
static unsigned needs(const Pet *p){
 if(p->stage==EGG||p->stage==DEPARTED)return 0;unsigned n=0;
 if(!p->sleep){if(!p->hunger)n|=NEED_FOOD;if(!p->mood)n|=NEED_FUN;if(p->waste>=3)n|=NEED_WASH;if(p->prayer)n|=NEED_PRAISE;}
 else if(p->light)n|=NEED_LIGHT;if(p->sick)n|=NEED_MED;return n;
}
static void evolve(Pet *p){
 if(p->stage>=ADULT||p->age-p->stage_since<stage_duration[p->stage])return;
 if(p->stage>=LEGS&&p->sick&&p->age-p->stage_since<stage_duration[p->stage]+360)return;
 unsigned next=p->stage+1;p->stage=next;p->stage_since=p->age;
 if(next==TADPOLE){p->hunger=2;p->mood=3;p->power=25;}
 if(next==ADULT){if(p->care_misses<=2&&p->praise>=60&&p->power>=65)p->form=3;else if(p->care_misses<=5&&p->praise>=25)p->form=0;else if(p->care_misses<=12)p->form=1;else p->form=2;p->discovered|=1u<<p->form;}
}
static void minute_pet(Pet *p,unsigned minute_of_day){
 if(p->stage==DEPARTED)return;p->age++;
 if(p->stage==EGG){evolve(p);return;}
 unsigned hour=minute_of_day/60,sleep_start=p->stage==TADPOLE?20:21,was=p->sleep;
 p->sleep=hour>=sleep_start||hour<7;if(was&&!p->sleep)p->light=1;
 if(!p->sleep){
 unsigned h=p->stage==TADPOLE?18:45,m=p->stage==TADPOLE?22:65;
 if(++p->last_hunger>=h){p->last_hunger=0;p->hunger=dec(p->hunger,1);}
 if(++p->last_mood>=m){p->last_mood=0;p->mood=dec(p->mood,1);}
 if(++p->last_power>=40){p->last_power=0;
   p->power=dec(p->power,(nutrition(p)<24&&reserve(p)>65)?2:1);
   if(!p->hunger)set_condition(p,dec(nutrition(p),2),reserve(p));
 }
 if(++p->last_waste>=(p->stage==TADPOLE?28:90)){p->last_waste=0;p->waste=cap(p->waste+1,4);}
 if(!p->prayer&&++p->last_prayer>=(p->stage==TADPOLE?45:150)){p->last_prayer=0;p->prayer=1;p->praise_wait=0;}
 if(p->prayer&&++p->praise_wait>=25){p->prayer=0;p->praise_wait=0;p->praise=dec(p->praise,5);p->care_misses++;}
 }
 if(p->waste>=4||p->candy>=6||(!p->hunger&&!p->mood)){if(++p->neglected>=45&&!p->sick){p->sick=2+random_pet(p)%2;p->illness_age=0;p->neglected=0;}}
 else p->neglected=0;
 if(p->sick){p->illness_age++;if(p->illness_age%90==0)p->power=dec(p->power,4);}else p->illness_age=0;
 unsigned att=needs(p)&~NEED_PRAISE;if(att){if(!p->attention)p->last_attention=0;if(++p->last_attention>=30){unsigned new_miss=att&~p->missed_mask;if(new_miss){p->care_misses++;p->missed_mask|=new_miss;}p->last_attention=0;}}else p->last_attention=0;
 p->missed_mask&=att;p->attention=att;
 if((p->sick&&p->illness_age>=12*60)||p->care_misses>=50||(p->age>=(14u+(p->form==3?7:0))*24*60)){p->stage=DEPARTED;p->retired=1;p->sleep=0;return;}evolve(p);
}
static void advance_pet(Pet *p,uint32_t now,unsigned local_minute){
 if(now<p->last_minute){p->last_minute=now;return;}uint32_t dt=now-p->last_minute;if(dt>MAX_CATCHUP)dt=MAX_CATCHUP;unsigned start=(local_minute+1440-(dt%1440))%1440;
 for(uint32_t i=0;i<dt;i++) minute_pet(p,(start+i+1)%1440);p->last_minute=now;
}
static int living(Pet *p){if(p->stage==EGG)return MSG_TOO_YOUNG;if(p->stage==DEPARTED)return MSG_LEFT;return MSG_OK;}
static int act_feed(Pet *p,int candy,int protected_candy){
 int r=living(p);if(r)return r;if(p->sleep)return MSG_ASLEEP;
 if(candy){if(!protected_candy)return MSG_EMPTY;if(p->power>=100&&p->mood>=4)return MSG_FULL;p->power=cap(p->power+14,100);p->mood=cap(p->mood+1,4);p->candy++;set_condition(p,dec(nutrition(p),8),cap(reserve(p)+4,100));}
 else{if(p->hunger>=4)return MSG_FULL;p->hunger++;p->power=cap(p->power+2,100);p->candy=dec(p->candy,1);set_condition(p,cap(nutrition(p)+8,100),reserve(p));}p->care_actions++;return MSG_OK;
}
/* Three balanced stage-aware meals plus a rich occasional pond treat.
 * Existing candy token remains a counter for rich treats, not a human sweet.
 */
static int act_food(Pet*p,int option,int protected_treat){
    if(option==3)return act_feed(p,1,protected_treat);
    int r=act_feed(p,0,1);
    if(r==MSG_OK){
        if(option==1)set_condition(p,cap(dec(nutrition(p),2),100),cap(reserve(p)+1,100));
        else if(option==2){set_condition(p,cap(nutrition(p)+3,100),reserve(p));p->power=cap(p->power+3,100);}
    }
    return r;
}
static int act_clean(Pet *p){int r=living(p);if(r)return r;if(!p->waste)return MSG_EMPTY;p->waste=0;p->care_actions++;return MSG_OK;}
static int act_medicine(Pet *p){int r=living(p);if(r)return r;if(!p->sick)return MSG_NOT_SICK;p->sick--;p->illness_age=0;p->candy=0;p->care_actions++;return MSG_OK;}
static int act_praise(Pet *p){int r=living(p);if(r)return r;if(p->sleep)return MSG_ASLEEP;if(!p->prayer)return MSG_NOT_PRAYING;p->prayer=0;p->praise_wait=0;p->praise=cap(p->praise+12,100);p->power=cap(p->power+8,100);p->mood=cap(p->mood+1,4);p->care_actions++;return MSG_OK;}
static void act_game(Pet *p,unsigned score){if(living(p)||p->sleep)return;p->games++;p->best_score=score>p->best_score?score:p->best_score;if(score>=3){p->wins++;p->mood=cap(p->mood+1,4);p->power=cap(p->power+(score==5?8:4),100);set_condition(p,cap(nutrition(p)+2,100),reserve(p)>35?dec(reserve(p),2):reserve(p));}p->care_actions++;}
#endif
