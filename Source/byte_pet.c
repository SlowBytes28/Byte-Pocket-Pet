/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "plugin.h"
#include "byte_engine.h"
#include "byte_sprites.h"
#if LCD_WIDTH != 138 || LCD_HEIGHT != 110 || LCD_DEPTH != 2
#error Byte Pocket Pet is designed for the 138x110, 2-bit iPod mini screen.
#endif
#define SAVE_A PLUGIN_GAMES_DATA_DIR "/byte-pet-a.dat"
#define SAVE_B PLUGIN_GAMES_DATA_DIR "/byte-pet-b.dat"
#define SAVE_TMP PLUGIN_GAMES_DATA_DIR "/byte-pet.tmp"
enum { HOME,HEALTH,FEED,LIGHT,STAR_GAME,CANDY_GAME,CLOCK_VIEW,EXIT_VIEW,NEW_GAME,ABOUT };
enum { R_NONE,R_FOOD,R_CANDY,R_CLEAN,R_MED,R_PRAISE,R_LIGHT,R_READY,R_WIN,R_LOSE,R_HATCH,R_EVOLVE,R_SLEEP,R_WAKE,R_REFUSE,R_PET };
static int reaction=R_NONE, reaction_prev_stage, old_light;
static long reaction_start, reaction_length;

static Pet pet;
static int screen=HOME,opt=0,sub=0,dirty=0,save_error=0;
static unsigned now_local,previous_save,rtc_valid,anim;
static uint32_t boot_minute,boot_ticks;
static long game_tick,game_start,jump_tick,message_until,hit_tick,clear_tick;
static int game_round,game_score,game_x,game_leap,game_hit,candy_saved,food_choice;
static const char *notice="";
static const char *tabs[]={"COM.","LUZ","JUEGO","CURA","ASEO","EST.","ELOG.","AVISO"};
static const char *stage_names[]={"Huevos","Renacuajo","Patas","Rana joven","Byte adulto","Se fue"};
static const char *form_names[]={"Byte sereno","Byte curioso","Byte sonador","Byte radiante"};
static const char *action_msg[]={"Listo!","Byte duerme","Esta satisfecho","No esta enfermo","No pide elogios","No tiene hambre","Nada que hacer","Es muy pequeno","Byte ya se fue"};
static const unsigned colors[]={LCD_WHITE,LCD_LIGHTGRAY,LCD_DARKGRAY,LCD_BLACK};
static void fg(unsigned v){rb->lcd_set_foreground(colors[v]);}
static void rect(int x,int y,int w,int h,unsigned c){fg(c);rb->lcd_drawrect(x,y,w,h);}
static void fill(int x,int y,int w,int h,unsigned c){if(w>0&&h>0){fg(c);rb->lcd_fillrect(x,y,w,h);}}
static void line(int x,int y,int a,int b,unsigned c){fg(c);rb->lcd_drawline(x,y,a,b);}
static void txt(int x,int y,const char *s,unsigned c){fg(c);rb->lcd_set_drawmode(DRMODE_FG);rb->lcd_putsxy(x,y,(const unsigned char*)s);rb->lcd_set_drawmode(DRMODE_SOLID);}
static void center(int x,int y,const char *s,unsigned c){int w,h;rb->lcd_getstringsize((const unsigned char*)s,&w,&h);txt(x-w/2,y,s,c);}
static void star(int x,int y,unsigned c){
 line(x,y-5,x+2,y-1,c);line(x+2,y-1,x+5,y-1,c);line(x+5,y-1,x+3,y+1,c);line(x+3,y+1,x+4,y+5,c);
 line(x+4,y+5,x,y+3,c);line(x,y+3,x-4,y+5,c);line(x-4,y+5,x-3,y+1,c);line(x-3,y+1,x-5,y-1,c);line(x-5,y-1,x-2,y-1,c);line(x-2,y-1,x,y-5,c);line(x-2,y,x+2,y,c);line(x-2,y+1,x+2,y+1,c);
}
static void heart(int x,int y,int full){
 static const unsigned short shape[]={0x0ee,0x1ff,0x1ff,0x0fe,0x07c,0x038,0x010};
 for(int row=0;row<7;row++)for(int col=0;col<9;col++){
 if(!(shape[row]&(1u<<col)))continue;
 if(full||row==0||row==6||col==0||col==8||!(shape[row]&(1u<<(col?col-1:0)))||!(shape[row]&(1u<<(col<8?col+1:8)))||!(shape[row?row-1:0]&(1u<<col))||!(shape[row<6?row+1:6]&(1u<<col)))fill(x+col,y+row,1,1,3);
 }
}
static void hearts(int x,int y,unsigned n){for(int j=0;j<4;j++)heart(x+j*10,y,j<(int)n);}
static void bar(int x,int y,unsigned v){rect(x,y,54,8,3);fill(x+2,y+2,(int)(v*50/100),4,3);}
static unsigned pixel_at(int idx,int y,int x){
    unsigned pos=(unsigned)(y*28+x);
    return (byte_sprites[idx][pos/4]>>((pos%4)*2))&3u;
}
static void draw_scaled(int idx,int x,int y,int size,int flip){
    for(int row=0;row<28;row++){
        int col=0,y0=y+row*size/28,y1=y+(row+1)*size/28;
        int extra=idx>=FROG_BASE&&row>=18?(reserve(&pet)>=66?2:reserve(&pet)<=40?-1:0):0;
        while(col<28){
            unsigned c=pixel_at(idx,row,flip?27-col:col);int start=col++;
            while(col<28&&pixel_at(idx,row,flip?27-col:col)==c)col++;
            int x0=x-extra+start*(size+2*extra)/28,x1=x-extra+col*(size+2*extra)/28;
            if(c)fill(x0,y0,x1-x0,y1-y0,c);
        }
    }
}
static unsigned elapsed_ticks(void){return (uint32_t)*rb->current_tick-boot_ticks;}
static unsigned phase10(void){return (elapsed_ticks()%(HZ*26u))*10u/HZ;}
static int motion_frame(void){return (int)((elapsed_ticks()/(HZ/5?HZ/5:1))%2);}
static int active_reaction(void){return reaction!=R_NONE&&TIME_BEFORE(*rb->current_tick,reaction_start+reaction_length);}
static int reaction_progress(void){
    long dt=*rb->current_tick-reaction_start;
    if(dt<0)return 0;
    if(dt>=reaction_length||reaction_length<=0)return 100;
    return (int)(dt*100/reaction_length);
}
static void react(int kind,int tenths){
    reaction=kind;reaction_start=*rb->current_tick;reaction_length=HZ*tenths/10;
}
static int sprite_index(int stage,int pose,int frame){
    if(stage==EGG)return 0;
    if(stage==TADPOLE||stage==LEGS){
        int e=0;
        if(pose==POSE_SLEEP||pose==POSE_TIRED||pose==POSE_BLINK)e=1;
        if(pose==POSE_HAPPY||pose==POSE_PRAISE)e=2;
        if(pose==POSE_SICK||pose==POSE_SAD)e=3;
        if(pose==POSE_EAT||pose==POSE_HUNGRY)e=4;
        return 1+(stage-1)*10+e*2+(frame&1);
    }
    int family=stage==FROGLET?0:1+(int)pet.form;
    return FROG_BASE+family*POSE_COUNT+pose;
}
static int resting_pose(void){
    unsigned t=phase10();
    if(pet.sleep)return POSE_SLEEP;
    if(pet.sick)return (t%28<22)?POSE_SICK:POSE_TIRED;
    if(!pet.hunger)return (t%23<15)?POSE_HUNGRY:POSE_SAD;
    if(!pet.mood)return POSE_SAD;
    if(pet.power<12||(nutrition(&pet)<24&&t%40<20))return POSE_TIRED;
    if(t%37<2)return POSE_BLINK;
    if(pet.mood==4&&t%70>62)return POSE_HAPPY;
    return POSE_NEUTRAL;
}
static int pet_index(void){return sprite_index(pet.stage,resting_pose(),motion_frame());}
static void draw_sprite(int idx,int x,int y,int z){draw_scaled(idx,x,y,28*z,0);}
static void draw_pet(int x,int y,int z){draw_sprite(pet_index(),x,y,z);}
static void title(const char*s){txt(4,20,s,3);}
static void bottom(const char*s){center(69,83,s,3);}
static void base(void){
 rb->lcd_set_background(LCD_WHITE);rb->lcd_set_foreground(LCD_BLACK);rb->lcd_set_drawmode(DRMODE_SOLID);rb->lcd_clear_display();
 for(int i=0;i<8;i++){int x=(i%4)*34+1,y=i<4?1:94;if(i==opt){fill(x,y,32,14,3);center(x+16,y+3,tabs[i],0);}else{rect(x,y,32,14,1);center(x+16,y+3,tabs[i],3);}}
 if(needs(&pet))fill(132,94,4,4,3);
 line(0,17,137,17,2);line(0,91,137,91,2);
}
static uint32_t time_minute(void){
 struct tm*t=rb->get_time();
 if(t&&t->tm_year>=100&&t->tm_year<138&&t->tm_mon>=0&&t->tm_mon<12&&t->tm_hour>=0&&t->tm_hour<24&&t->tm_min>=0&&t->tm_min<60){
 struct tm copy=*t;time_t epoch=rb->mktime(&copy);if(epoch>0){now_local=(unsigned)(t->tm_hour*60+t->tm_min);rtc_valid=1;return (uint32_t)epoch/60u;}}
 rtc_valid=0;uint32_t elapsed=((uint32_t)*rb->current_tick-boot_ticks)/(HZ*60u);now_local=(boot_minute+elapsed)%1440u;return boot_minute+elapsed;
}
static int load_one(const char*name,Pet*out){int fd=rb->open(name,O_RDONLY);if(fd<0)return 0;int n=rb->read(fd,out,sizeof(*out));rb->close(fd);return n==(int)sizeof(*out)&&valid_pet(out);}
static int save(void){
 Pet copy=pet;copy.sequence++;copy.checksum=checksum_pet(&copy);
 const char*name=(copy.sequence&1)?SAVE_A:SAVE_B;rb->mkdir(PLUGIN_GAMES_DATA_DIR);
 int fd=rb->open(SAVE_TMP,O_WRONLY|O_CREAT|O_TRUNC,0666);if(fd<0){save_error=1;return 0;}
 int n=rb->write(fd,&copy,sizeof(copy));int close_result=rb->close(fd);
 if(n!=(int)sizeof(copy)||close_result<0){rb->remove(SAVE_TMP);save_error=1;return 0;}
 rb->remove(name);if(rb->rename(SAVE_TMP,name)<0){save_error=1;return 0;}
 pet.sequence=copy.sequence;pet.checksum=copy.checksum;previous_save=pet.last_minute;dirty=0;save_error=0;return 1;
}
static void usb_save(void*arg){(void)arg;uint32_t now=time_minute();advance_pet(&pet,now,now_local);save();}
static void show(const char*s){notice=s;message_until=*rb->current_tick+HZ*3;}
static void acted(int result){show(action_msg[result]);if(result==MSG_OK){dirty=1;save();}}
static void acted_react(int result,int action){
    acted(result);
    if(result==MSG_OK)react(action,16);
    else if(result==MSG_NOT_PRAYING&&action==R_PRAISE)react(R_PET,12);
    else if(pet.stage!=EGG&&pet.stage!=DEPARTED&&!pet.sleep)react(R_REFUSE,7);
}
static void bubble(int x,int y,int r,unsigned c){rect(x-r,y-r,r*2+1,r*2+1,c);fill(x-r+1,y-r+1,1,1,0);}
static const char *food_name(int option){
    static const char *larva[]={"Algas","Brotes","Plancton","Alga rica"};
    static const char *frog[]={"Mosca","Gusano","Grillo","Larva rica"};
    return (pet.stage<=LEGS?larva:frog)[option&3];
}
static void food_icon(int x,int y,int option){
    if(pet.stage<=LEGS){
        if(option==2){for(int i=0;i<4;i++)bubble(x+3+i*3,y+2+(i%2)*4,1,2);}
        else {line(x+8,y+1,x+8,y+11,3);line(x+8,y+5,x+3,y+2,3);line(x+8,y+7,x+13,y+3,3);fill(x+3,y+2,4,2,2);fill(x+11,y+2,4,3,2);if(option==3)fill(x+5,y+7,7,4,2);}
    }else if(option==0){fill(x+6,y+3,5,7,3);rect(x+2,y+1,5,4,2);rect(x+11,y+1,5,4,2);line(x+7,y+10,x+5,y+12,3);line(x+10,y+10,x+12,y+12,3);}
    else if(option==2){fill(x+5,y+4,10,4,3);fill(x+12,y+2,4,3,3);line(x+5,y+6,x+1,y+11,3);line(x+9,y+7,x+7,y+12,3);line(x+13,y+6,x+16,y+11,3);}
    else {for(int i=0;i<4;i++)rect(x+i*3,y+3+(i%2)*2,4,4,option==3?2:3);fill(x+13,y+4,2,2,3);}
}
static void medicine_icon(int x,int y){
    rect(x,y,14,7,3);fill(x+1,y+1,6,5,1);fill(x+8,y+1,5,5,2);line(x+7,y,x+7,y+6,3);
}
static void pet_home_motion(int *x,int *y,int *size,int *pose,int *flip){
    unsigned t=phase10();int step=motion_frame();int sickish=pet.sick||!pet.hunger||!pet.mood||pet.power<12||(nutrition(&pet)<24&&t%45<24);
    *size=pet.stage==ADULT?54:pet.stage==FROGLET?50:48;
    *x=(138-*size)/2;*y=80-*size;*pose=resting_pose();*flip=0;
    if(pet.sleep){*y+=((t/9)%2);return;}
    if(pet.stage==TADPOLE||pet.stage==LEGS){
        if(!sickish){
            int u=t%120u;int dx=u<=60?u/3:(120-u)/3;
            *x+=dx-10;*flip=u<60;*y-=((t/4)%3);
        }
        return;
    }
    if(sickish){*y+=(t/12)%2;return;}
    if(t<65){return;}
    if(t<115){
        int p=(int)t-65;*x+=p<25?p/2:(50-p)/2;*pose=step?POSE_STEP_L:POSE_STEP_R;*flip=p>=25;*y-=step;
    }else if(t<155){return;}
    else if(t<190){
        int p=(int)t-155;int j=p%14;*x+=(p/2)-8;*pose=POSE_HOP;*y-=j<=7?j:14-j;*flip=0;
    }else if(t<218){
        int p=(int)t-190;*x+=p<14?-(p*2)/3:-((28-p)*2)/3;*pose=(t/2)%2?POSE_STEP_L:POSE_STEP_R;*flip=p<14;*y-=2+step;
    }
}
static void reaction_effect(int kind,int p,int *x,int *y,int *pose){
    int bounce=p%25;int lift=bounce<13?bounce/3:(25-bounce)/3;
    switch(kind){
    case R_FOOD:case R_CANDY:
        *pose=p>75?POSE_HAPPY:(p/13)%2?POSE_EAT:POSE_HUNGRY;
        if(p<65){int a=116-p/4;int h=58-p/20;food_icon(a,h,kind==R_CANDY?3:food_choice);}
        else{for(int i=0;i<4;i++){int dx=7+i*3;fill(96+dx-(p-65)/5,49+i*4,2,2,3);}}break;
    case R_CLEAN:
        *pose=POSE_HAPPY;
        for(int i=0;i<3;i++)bubble(12+((p*2+i*24)%114),63+(i%2)*9,2+i%2,2);
        line(4+p,77,24+p,77,2);line(9+p,79,29+p,79,1);break;
    case R_MED:
        *pose=p<45?POSE_EAT:p<75?POSE_BLINK:POSE_HAPPY;
        if(p<55)medicine_icon(115-p/3,53);
        else {for(int i=0;i<2;i++){int px=108+i*14,py=37+i*12-(p-55)/8;line(px-3,py,px+3,py,3);line(px,py-3,px,py+3,3);}}break;
    case R_PRAISE:case R_PET:
        *pose=POSE_PRAISE;*y-=lift;
        heart(107,48-p/10,1);heart(118,64-p/8,1);star(22,43+(p%10),2);break;
    case R_READY:case R_WIN:
        *pose=POSE_HOP;*y-=lift+2;
        star(22,44+p/10,3);star(112,56-p/7,3);if(kind==R_WIN)star(22,67-p/8,2);break;
    case R_LOSE:
        *pose=POSE_SAD;*x+=p%12<6?-2:2;fill(111,40+p/9,2,3,2);break;
    case R_REFUSE:
        *pose=POSE_SAD;*x+=p%16<8?-2:2;break;
    case R_LIGHT:
        *pose=pet.sleep?POSE_SLEEP:POSE_BLINK;break;
    case R_SLEEP:case R_WAKE:
        *pose=kind==R_SLEEP?POSE_SLEEP:POSE_HAPPY;*y+=kind==R_SLEEP?lift:0;break;
    case R_EVOLVE:
        *pose=POSE_HAPPY;*y-=lift;star(24,45+p/8,2);star(111,58-p/8,3);break;
    }
}
static void draw_home(void){
    char b[40];unsigned need=needs(&pet),t=phase10();
    rb->snprintf(b,sizeof(b),"Byte / %02u:%02u",now_local/60,now_local%60);
    int p=active_reaction()?reaction_progress():0;
    if(pet.stage==DEPARTED){title(b);star(69,43,3);star(48,56,2);star(90,55,2);center(69,66,"Byte se despidio",3);bottom("SELECT: nueva vida");return;}
    if(pet.stage==EGG){
        int shake=t%70u>60u?(int)(t%3)-1:0;
        draw_scaled(0,42+shake,26,54,0);title(b);
        if(t%70u>60u){line(98,48,101,45,2);line(23,48,20,45,2);}
        rb->snprintf(b,sizeof(b),"Eclosion: %u min",(unsigned)(pet.age<5?5-pet.age:0));
        bottom(save_error?"Error al guardar":b);return;
    }
    if(active_reaction()&&reaction==R_HATCH&&p<55){
        draw_scaled(0,42+(p%8<4?-2:2),26,54,0);
        line(61,39,64,43,3);line(64,43,60,46,3);line(60,46,64,51,3);
        star(24,42,2);star(111,53,3);title(b);bottom("Eclosion!");return;
    }
    int shade=pet.light?0:2;
    if(active_reaction()&&reaction==R_LIGHT){
        shade=p<35?(old_light?0:2):p<65?1:(pet.light?0:2);
    }
    if(shade){fill(1,29,136,52,(unsigned)shade);/* Keep a lighter care area with a visibly dim surrounding scene. */fill(26,29,86,52,1);}
    if(pet.sleep){
        line(8,79,130,79,shade?2:1);
        int z=(int)(t%24);txt(105,43-z/4,"Z",3);txt(116,37-z/6,"z",2);
        if(!pet.light){star(115,33,3);fill(112,29,1,1,1);}
    }else if(pet.stage==TADPOLE||pet.stage==LEGS){
        for(int i=0;i<3;i++)line(9+i*41,74+(int)((t/5+i)%2),34+i*40,74+(int)((t/5+i)%2),1);
        if(!pet.sick)bubble(111,48-(int)(t%16)/2,1,2);
    }else line(7,80,130,80,shade?2:1);
    for(unsigned i=0;i<pet.waste;i++){
        int xx=i%2?116:21,yy=i>=2?72:65;
        fill(xx-4,yy,9,3,2);fill(xx-2,yy-2,5,2,3);fill(xx,yy-4,1,2,3);
        if(pet.waste>=3){int f=(int)((t/2+i)%5);fill(xx-3+f,yy-9-f%2,1,1,3);}
    }
    int x,y,size,pose,flip;pet_home_motion(&x,&y,&size,&pose,&flip);
    if(active_reaction()){
        x=(138-size)/2;y=80-size;flip=0;
        reaction_effect(reaction,p,&x,&y,&pose);
        if(reaction==R_HATCH){pose=POSE_HAPPY;star(25,42,3);star(113,58,2);}
    }else if(!pet.sleep){
        if(pet.sick){line(111,36,117,36,3);line(114,33,114,39,3);fill(107,44+(t%9)/3,2,3,2);}
        else if(!pet.hunger){rect(108,35,15,10,3);line(112,37,119,37,2);line(112,42,119,42,2);}
        else if(!pet.mood){fill(112,37+(int)(t%8),2,3,2);}
        else if(pet.prayer)star(112,49,3);
        else if(pet.mood==4&&t%70>62)heart(111,40,1);
        if(pet.power<12)txt(109,30,"z",2);
    }
    if(y<23)y=23;
    draw_scaled(sprite_index(pet.stage,pose,motion_frame()),x,y,size,flip);
    title(b);if(need)txt(119,20,"!",3);
    if(save_error)bottom("Error al guardar");else if(active_reaction()&&(reaction==R_HATCH||reaction==R_EVOLVE))bottom(reaction==R_HATCH?"Eclosion!":"Byte crecio!");
    else if(active_reaction()&&reaction==R_READY)bottom("Vamos a jugar!");
    else if(TIME_BEFORE(*rb->current_tick,message_until))bottom(notice);
    else if(pet.sleep)bottom(pet.light?"Apaga la luz":"Durmiendo");else if(need&NEED_MED)bottom("Necesita medicina");else if(need&NEED_FOOD)bottom("Tiene hambre");else if(need&NEED_FUN)bottom("Quiere jugar");else if(need&NEED_WASH)bottom("Necesita aseo");else if(pet.prayer)bottom("Hora de elogiarlo");else bottom("Listo para jugar");
}
static void draw_health(void){
 char b[40];rb->snprintf(b,sizeof(b),"Estado / Dia %u",(unsigned)(pet.age/1440));title(b);
 if(sub==0){txt(5,32,"Hambre",3);hearts(94,32,pet.hunger);txt(5,44,"Animo",3);hearts(94,44,pet.mood);txt(5,56,"Energia",3);bar(79,56,pet.power);txt(5,69,"Merito",3);bar(79,69,pet.praise);rb->snprintf(b,sizeof(b),"Edad %ud %uh",(unsigned)(pet.age/1440),(unsigned)((pet.age/60)%24));bottom(b);}
 else if(sub==1){txt(5,31,stage_names[pet.stage],3);if(pet.stage==ADULT)txt(5,42,form_names[pet.form],3);rb->snprintf(b,sizeof(b),"Cuidados: %u",(unsigned)pet.care_actions);txt(5,53,b,3);rb->snprintf(b,sizeof(b),"Descuidos: %u",(unsigned)pet.care_misses);txt(5,64,b,3);rb->snprintf(b,sizeof(b),"Juegos %u Record %u",(unsigned)pet.games,(unsigned)pet.best_score);bottom(b);}
 else {
    unsigned weights[]={0,3,5,20,45,45};
    rb->snprintf(b,sizeof(b),"Peso: %ug",weights[pet.stage]*reserve(&pet)/50);txt(5,31,b,3);
    txt(5,45,"Nutricion",3);bar(79,45,nutrition(&pet));
    txt(5,59,"Reserva",3);bar(79,59,reserve(&pet));
    bottom("Rueda: otra pagina");
 }
}
static void option_box(int y,const char*l,int s){rect(68,y,62,19,3);if(s)fill(70,y+2,58,15,1);txt(74,y+6,l,3);}
static void draw_feed(void){
 title("Alimentar");draw_pet(7,26,2);
 for(int i=0;i<4;i++){int yy=29+i*13;rect(67,yy,65,12,3);if(i==sub)fill(69,yy+1,61,10,1);txt(70,yy+2,food_name(i),3);}
 bottom("Rueda / SELECT");
}
static void draw_light(void){title("Luz");draw_pet(8,26,2);option_box(32,"Encender",sub==0);option_box(56,"Apagar",sub==1);bottom("Rueda / SELECT");}
static void draw_candy(void){
 title("Protege el bocado!");draw_pet(8,26,2);food_icon(88,60,3);
 if(!candy_saved){int x=125-(int)((*rb->current_tick-game_start)*32/(HZ*3));if(x<98)x=98;line(x-11,40,x-5,44,3);line(x-5,44,x,39,3);line(x,39,x+5,44,3);line(x+5,44,x+11,40,3);fill(x-4,44,9,6,3);fill(x-3,46,1,1,0);fill(x+2,46,1,1,0);bottom("SELECT: ahuyentar");}else bottom("Bocado a salvo!");
}
static int jump_height(long tick){
    if(!game_leap)return 0;
    long span=HZ*12/10,dt=tick-jump_tick;
    if(dt<0||dt>=span)return 0;
    /* Parabolic flight: feet return to their exact starting surface. */
    return (int)((4L*22*dt*(span-dt))/(span*span));
}
static void draw_game(void){
    char b[36];rb->snprintf(b,sizeof(b),"Salto de estrellas %d/5",game_round);title(b);
    long tick=*rb->current_tick;
    int larvae=pet.stage==TADPOLE||pet.stage==LEGS;
    int y=(larvae?49:48)-jump_height(tick),x=42,pose=game_leap?POSE_HOP:POSE_NEUTRAL;
    bool collision=game_hit<0&&TIME_BEFORE(tick,hit_tick+HZ*7/10);
    bool cleared=game_hit>0&&TIME_BEFORE(tick,clear_tick+HZ*7/10);
    if(collision){x+=(tick/(HZ/10?HZ/10:1))%2?2:-2;pose=POSE_SICK;}
    if(larvae){
        line(6,76,131,76,2);line(6,78,131,78,3);
        for(int i=0;i<4;i++)line(9+i*30,74+(motion_frame()?1:0),30+i*30,74+(motion_frame()?1:0),1);
        if(game_leap&&jump_height(tick)<5){bubble(40,70,1,2);bubble(70,70,1,2);}
    }else line(6,78,131,78,3);
    draw_sprite(sprite_index(pet.stage,pose,motion_frame()),x,y,1);
    if(game_x>2&&game_x<136)star(game_x,72,3);
    if(game_x>13&&game_x<123){line(game_x+7,71,game_x+13,71,2);line(game_x+8,75,game_x+16,75,1);}
    if(collision){star(72,64,3);txt(73,49,"!",3);rb->snprintf(b,sizeof(b),"CHOQUE! %d/5",game_score);}
    else if(cleared){star(72,49,2);rb->snprintf(b,sizeof(b),"Bien! %d/5",game_score);}
    else rb->snprintf(b,sizeof(b),"SELECT: saltar %d",game_score);
    bottom(b);
}
static void draw_clock(void){char b[24];title("Reloj");rb->snprintf(b,sizeof(b),"%02u : %02u",now_local/60,now_local%60);center(69,43,b,3);center(69,59,rtc_valid?"Hora de Rockbox":"RTC no disponible",3);bottom("MENU: volver");}
static void draw_dialog(const char*t,const char*q,const char*a,const char*b){title(t);center(69,36,q,3);int x=12,y=57;rect(x,y,54,17,3);if(sub==0)fill(x+2,y+2,50,13,1);center(x+27,y+4,a,3);x=72;rect(x,y,54,17,3);if(sub==1)fill(x+2,y+2,50,13,1);center(x+27,y+4,b,3);bottom("Rueda / SELECT");}
static void paint(void){
 base();switch(screen){case HOME:draw_home();break;case HEALTH:draw_health();break;case FEED:draw_feed();break;case LIGHT:draw_light();break;case STAR_GAME:draw_game();break;case CANDY_GAME:draw_candy();break;case CLOCK_VIEW:draw_clock();break;case EXIT_VIEW:draw_dialog("Salir","Guardar y salir?","Si","No");break;case NEW_GAME:draw_dialog("Nueva vida","Empezar otra vez?","Si","No");break;case ABOUT:title("BYTE POCKET PET");center(69,40,"Gen3 inspirado",3);center(69,53,"1.1 / iPod mini 2G",3);bottom("MENU: volver");break;}rb->lcd_update();
}
static void start_round(void){game_x=130;game_leap=0;game_hit=0;game_tick=*rb->current_tick;game_start=game_tick;hit_tick=clear_tick=0;}
static void start_game(void){if(living(&pet)){acted(living(&pet));return;}if(pet.sleep){acted(MSG_ASLEEP);return;}react(R_READY,11);show("Vamos a jugar!");}
static void update_game(void){
 long tick=*rb->current_tick;
 if(reaction!=R_NONE&&!active_reaction()){
    int finished=reaction;reaction=R_NONE;
    if(finished==R_READY&&screen==HOME){screen=STAR_GAME;game_round=1;game_score=0;start_round();}
 }

 if(screen==CANDY_GAME){
 if(candy_saved&&TIME_AFTER(tick,game_tick+HZ/2)){screen=HOME;acted_react(act_food(&pet,3,1),R_CANDY);return;}
 if(!candy_saved&&TIME_AFTER(tick,game_start+HZ*3)){screen=HOME;show("El ladron se lo llevo");react(R_LOSE,13);return;}
 }else if(screen==STAR_GAME){
 long elapsed=tick-game_start;game_x=130-(int)(elapsed*(30+game_round*3)/HZ);
 if(game_leap&&TIME_AFTER(tick,jump_tick+HZ*12/10))game_leap=0;
 /* Score only when the obstacle has fully crossed the collision region.
    A stationary frog or mistimed jump visibly takes the hit for this round. */
 if(!game_hit&&game_x<=64&&game_x>=48&&jump_height(tick)<10){game_hit=-1;hit_tick=tick;game_leap=0;}
 if(!game_hit&&game_x<48){game_hit=1;clear_tick=tick;game_score++;}
 if(game_x<4){if(game_round>=5){static char complete[30];act_game(&pet,(unsigned)game_score);save();screen=HOME;rb->snprintf(complete,sizeof(complete),"Estrellas: %d/5",game_score);show(complete);react(game_score>=3?R_WIN:R_LOSE,18);}else{game_round++;start_round();}}
 }
}
static void pick_home(void){
 if(pet.stage==DEPARTED){screen=NEW_GAME;sub=1;return;}
 switch(opt){case 0:if(living(&pet))acted(living(&pet));else if(pet.sleep)acted(MSG_ASLEEP);else{screen=FEED;sub=0;}break;case 1:screen=LIGHT;sub=pet.light?0:1;break;case 2:start_game();break;case 3:acted_react(act_medicine(&pet),R_MED);break;case 4:acted_react(act_clean(&pet),R_CLEAN);break;case 5:screen=HEALTH;sub=0;break;case 6:acted_react(act_praise(&pet),R_PRAISE);break;case 7:if(needs(&pet)&NEED_MED)opt=3;else if(needs(&pet)&NEED_FOOD)opt=0;else if(needs(&pet)&NEED_FUN)opt=2;else if(needs(&pet)&NEED_WASH)opt=4;else if(needs(&pet)&NEED_PRAISE)opt=6;else if(needs(&pet)&NEED_LIGHT)opt=1;else show("Sin avisos");break;}
}
static int buttons(long b){
 if(b&SYS_EVENT||b&BUTTON_REL||b==BUTTON_NONE)return 0;int repeated=(b&BUTTON_REPEAT)!=0;b&=~BUTTON_REPEAT;
 if(b==BUTTON_SCROLL_FWD||b==BUTTON_SCROLL_BACK||b==BUTTON_LEFT||b==BUTTON_RIGHT){int d=(b==BUTTON_SCROLL_FWD||b==BUTTON_RIGHT)?1:-1;if(screen==HOME)opt=(opt+d+8)%8;else if(screen==FEED)sub=(sub+d+4)%4;else if(screen==HEALTH)sub=(sub+d+3)%3;else if(screen==LIGHT||screen==EXIT_VIEW||screen==NEW_GAME)sub=1-sub;return 0;}
 if(repeated)return 0;if(b==BUTTON_MENU){reaction=R_NONE;if(screen!=HOME){screen=HOME;return 0;}screen=EXIT_VIEW;sub=1;return 0;}
 if(b==BUTTON_PLAY){if(screen==HOME){screen=CLOCK_VIEW;return 0;}if(screen==CLOCK_VIEW)screen=ABOUT;return 0;}if(b!=BUTTON_SELECT)return 0;if(screen==HOME&&active_reaction())return 0;
 switch(screen){case HOME:pick_home();break;case FEED:food_choice=sub;if(sub<3){screen=HOME;acted_react(act_food(&pet,sub,1),R_FOOD);}else if(random_pet(&pet)%3==0){screen=CANDY_GAME;game_start=*rb->current_tick;candy_saved=0;}else{screen=HOME;acted_react(act_food(&pet,3,1),R_CANDY);}break;case LIGHT:old_light=pet.light;pet.light=sub==0;save();screen=HOME;show(pet.light?"Luz encendida":"Luz apagada");if(old_light!=(int)pet.light)react(R_LIGHT,11);break;
 case HEALTH:sub=(sub+1)%3;break;case STAR_GAME:if(!game_leap&&!(game_hit<0&&TIME_BEFORE(*rb->current_tick,hit_tick+HZ/2))){game_leap=1;jump_tick=*rb->current_tick;}break;case CANDY_GAME:candy_saved=1;game_tick=*rb->current_tick;break;case CLOCK_VIEW:case ABOUT:screen=HOME;break;
 case EXIT_VIEW:if(sub==0){if(save())return 1;screen=HOME;show("Error al guardar");}else screen=HOME;break;
 case NEW_GAME:if(sub==0){uint32_t sequence=pet.sequence,found=pet.discovered,gen=pet.generation+1;uint32_t now=time_minute();init_pet(&pet,now,gen,found);pet.sequence=sequence;save();opt=0;}screen=HOME;break;}
 return 0;
}
enum plugin_status plugin_start(const void*parameter){
 (void)parameter;Pet a,b;rb->lcd_setfont(FONT_SYSFIXED);boot_ticks=(uint32_t)*rb->current_tick;boot_minute=0;
 int va=load_one(SAVE_A,&a),vb=load_one(SAVE_B,&b);
 if(va||vb){pet=(va&&(!vb||a.sequence>=b.sequence))?a:b;migrate_condition(&pet);boot_minute=pet.last_minute;reaction_prev_stage=pet.stage;uint32_t now=time_minute();advance_pet(&pet,now,now_local);if(reaction_prev_stage!=(int)pet.stage&&pet.stage!=DEPARTED)react(reaction_prev_stage==EGG?R_HATCH:R_EVOLVE,22);}
 else{uint32_t now=time_minute();init_pet(&pet,now,1,0);}
 save();previous_save=pet.last_minute;
 while(1){uint32_t now=time_minute(),old=pet.last_minute;unsigned before=pet.stage,was_sleep=pet.sleep;advance_pet(&pet,now,now_local);
 if(before!=pet.stage&&pet.stage!=DEPARTED){reaction_prev_stage=before;react(before==EGG?R_HATCH:R_EVOLVE,22);}
 else if(was_sleep!=pet.sleep&&!active_reaction()&&screen==HOME)react(pet.sleep?R_SLEEP:R_WAKE,13);
 if(old!=pet.last_minute)dirty=1;if(dirty&&pet.last_minute-previous_save>=5)save();update_game();anim++;paint();long bcode=rb->button_get_w_tmo(screen==STAR_GAME||screen==CANDY_GAME?HZ/20:active_reaction()?HZ/12:pet.sleep?HZ/4:HZ/8);if(rb->default_event_handler_ex(bcode,usb_save,NULL)==SYS_USB_CONNECTED)return PLUGIN_USB_CONNECTED;if(buttons(bcode))break;}
 return PLUGIN_OK;
}
