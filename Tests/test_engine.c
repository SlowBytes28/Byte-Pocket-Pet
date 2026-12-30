#include <stdio.h>
#include <assert.h>
#include "../Source/byte_engine.h"
static unsigned checks;
#define T(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 Pet p;T(sizeof(Pet)==160);init_pet(&p,1000,1,0);T(p.stage==EGG&&nutrition(&p)==50&&reserve(&p)==50);
 /* Exact old save layout: reserved pause word 0, legacy checksum unchanged. */
 p.condition=0;p.checksum=checksum_pet(&p);T(valid_pet(&p));migrate_condition(&p);T(nutrition(&p)==50&&reserve(&p)==50);p.checksum=checksum_pet(&p);T(valid_pet(&p));
 advance_pet(&p,1004,600);T(p.stage==EGG);advance_pet(&p,1005,601);T(p.stage==TADPOLE&&p.hunger==2);
 T(act_food(&p,0,1)==MSG_OK&&p.hunger==3&&nutrition(&p)==58&&reserve(&p)==50);
 T(act_food(&p,1,1)==MSG_OK&&p.hunger==4&&nutrition(&p)==64&&reserve(&p)==51);
 T(act_food(&p,2,1)==MSG_FULL);
 p.hunger=3;p.power=10;T(act_food(&p,2,1)==MSG_OK&&p.power==15&&nutrition(&p)==75);
 T(act_food(&p,3,0)==MSG_EMPTY&&p.candy==0);
 p.power=0;p.mood=0;for(int j=0;j<4;j++)T(act_food(&p,3,1)==MSG_OK);
 T(p.candy==4&&reserve(&p)==67&&nutrition(&p)==43);
 act_game(&p,5);T(reserve(&p)==65&&nutrition(&p)==45&&p.wins==1&&p.best_score==5);
 p.waste=3;T(needs(&p)&NEED_WASH);T(act_clean(&p)==MSG_OK&&p.waste==0);T(act_clean(&p)==MSG_EMPTY);
 p.sick=3;T(act_medicine(&p)==MSG_OK&&p.sick==2);T(act_medicine(&p)==MSG_OK&&p.sick==1);T(act_medicine(&p)==MSG_OK&&p.sick==0);T(act_medicine(&p)==MSG_NOT_SICK);
 p.prayer=1;T(act_praise(&p)==MSG_OK&&p.praise==12&&!p.prayer);T(act_praise(&p)==MSG_NOT_PRAYING);
 minute_pet(&p,22*60);T(p.sleep&&needs(&p)&NEED_LIGHT);T(act_food(&p,0,1)==MSG_ASLEEP);p.light=0;T(!(needs(&p)&NEED_LIGHT));minute_pet(&p,7*60);T(!p.sleep&&p.light);
 p.checksum=checksum_pet(&p);T(valid_pet(&p));p.hunger=9;T(!valid_pet(&p));p.hunger=4;p.checksum=checksum_pet(&p);T(valid_pet(&p));
 init_pet(&p,0,1,0);for(int i=1;i<=4*1440;i++){advance_pet(&p,(uint32_t)i,(unsigned)(i%1440));if(p.stage==EGG)continue;if(p.sleep){p.light=0;continue;}if(p.hunger<4)act_food(&p,2,1);if(p.waste)act_clean(&p);if(p.prayer)act_praise(&p);if(p.mood<4)act_game(&p,5);if(p.power<40)act_food(&p,3,1);while(p.sick)act_medicine(&p);}
 T(p.stage==ADULT&&p.form==3&&p.care_misses<=2);
 for(int i=0;i<4;i++){init_pet(&p,100,1,0);p.stage=FROGLET;p.age=stage_duration[FROGLET];const unsigned m[]={4,8,20,0};p.care_misses=m[i];p.praise=70;p.power=80;evolve(&p);T(p.stage==ADULT&&p.form==(unsigned)i&&p.discovered==(1u<<i));}
 init_pet(&p,100,1,0);advance_pet(&p,100+24*60*10,600);T(p.stage==DEPARTED&&p.retired);
 unsigned old=p.age;advance_pet(&p,p.last_minute+30,630);T(p.age==old);advance_pet(&p,50,600);T(p.last_minute==50&&p.age==old);
 for(unsigned seed=1;seed<=500;seed++){init_pet(&p,seed,1,0);for(unsigned i=1;i<=1000;i++){advance_pet(&p,seed+i,(seed+i)%1440);unsigned r=random_pet(&p)%8;switch(r){case 0:case 1:case 2:case 3:act_food(&p,r,1);break;case 4:act_clean(&p);break;case 5:act_medicine(&p);break;case 6:act_praise(&p);break;case 7:act_game(&p,random_pet(&p)%6);break;}if(p.hunger>4||p.mood>4||p.power>100||p.praise>100||p.sick>3||p.waste>4||p.stage>DEPARTED||nutrition(&p)>100||reserve(&p)>100)return 2;}}
 printf("PASS: %u assertions, legacy 160-byte migration and 500,000 randomized transitions.\n",checks);return 0;
}
