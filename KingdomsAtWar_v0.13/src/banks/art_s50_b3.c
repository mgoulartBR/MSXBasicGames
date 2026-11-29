#include "../shared.h"
/* Title and main menu (first piece of the game shell). All texts come from tr() (tools/i18n.py). */
#include "../text.h"
#include "../screens.h"
#define ITEM_Y 176
extern u8 music_cur;
static u8 slen(const c8* s) {u8 n=0;while(s[n])++n;return n;}
static void band_clear(void) {video_fill(0,168,256,40,1);}
static void draw_title(void) {
 band_clear();
 video_text(128-(u8)(slen(tr(TXT_TITLE))*4),176,tr(TXT_TITLE));
 video_text(128-(u8)(slen(tr(TXT_PRESS))*4),192,tr(TXT_PRESS));
}
/* ---- Password: progress (side, mission) and options in 6 characters (tools/password.py is the same algorithm). ---- */
extern u8 kbrow[9];
#define PW_K 0x1D3A5B79UL
#define PW_KI 0x16A61EC9UL
static const c8 pw_alpha[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
/* 32-bit product by shift-and-add: the library __mullong would sit in the fixed area (_HOME) and was pushed past A000h */
static u32 mul32(u32 a,u32 b) {u32 r=0;while(b) {if(b&1)r+=a;a<<=1;b>>=1;}return r;}
static u32 pw_mix(u8 w) {u32 m=mul32((u32)w,0x9E3779B1UL)+0x7F4A7C15UL;m^=m>>13;m=mul32(m,0x85EBCA6BUL);m^=m>>16;return m&0x3FFFFFUL;}
static void pw_make(c8* o,u8 sd,u8 mis) {
 u8 w=(u8)((sd<<7)|((mis&7)<<4)|(opt_music<<3)|(opt_sfx<<2)|(opt_vol-1)),i;
 u32 p=mul32(((u32)w<<22)|pw_mix(w),PW_K)&0x3FFFFFFFUL;
 for(i=0;i<6;++i) {o[5-i]=pw_alpha[p&31];p>>=5;}
 o[6]=0;
}
static u8 pw_parse(const c8* t) {
 u32 p=0,v;u8 i,j,w;
 for(i=0;i<6;++i) {for(j=0;j<32 && pw_alpha[j]!=t[i];++j){} if(j==32)return 0;p=(p<<5)|j;}
 v=mul32(p,PW_KI)&0x3FFFFFFFUL;w=(u8)(v>>22);
 if((v&0x3FFFFFUL)!=pw_mix(w))return 0;
 side=w>>7;mission_n=(w>>4)&7;opt_music=(w>>3)&1;opt_sfx=(w>>2)&1;opt_vol=(u8)((w&3)+1);
 return 1;
}
/* A newly pressed character key (letters except I/O, digits 2..9), 8 = backspace, 13 = enter, 27 = escape, 0 = none. kprev: the rows of the last call. */
static u8 pw_key(u8* kprev) {
 static const c8 row2[8]={0,0,0,0,0,0,'A','B'},row3[8]={'C','D','E','F','G','H',0,'J'},row4[8]={'K','L','M','N',0,'P','Q','R'},row5[8]={'S','T','U','V','W','X','Y','Z'};
 u8 r,b,e,ret=0;
 for(r=0;r<8;++r) {
  e=(u8)(kprev[r]&~kbrow[r]);kprev[r]=kbrow[r];
  if(!e || ret)continue;
  for(b=0;b<8;++b)if(e&(1<<b)) {
   c8 c=0;
   if(r==0 && b>=2)c='0'+b; else if(r==1 && b<2)c='8'+b;
   else if(r==2)c=row2[b]; else if(r==3)c=row3[b]; else if(r==4)c=row4[b]; else if(r==5)c=row5[b];
   else if(r==7 && b==7)c=13; else if(r==7 && b==2)c=27; else if(r==7 && b==5)c=8; /* RET, ESC, BS */
   if(c){ret=(u8)c;break;}
  }
 }
 return ret;
}
static void pw_draw(const c8* buf,u8 n,u8 bad) {
 c8 line[10];u8 i;
 band_clear();
 video_text(128-(u8)(slen(tr(TXT_PW_LABEL))*4),168,tr(TXT_PW_LABEL));
 for(i=0;i<6;++i)line[i]=i<n?buf[i]:'_';
 line[6]=0;video_text(104,184,line);
 if(bad)video_text(128-(u8)(slen(tr(TXT_PW_BAD))*4),192,tr(TXT_PW_BAD)); else video_text(128-(u8)(slen(tr(TXT_PW_HINT))*4),192,tr(TXT_PW_HINT));
}
/* Password entry screen: returns 1 when a valid password was applied (side, mission, options), 0 on Esc. */
static u8 pw_enter(void) {
 c8 buf[8];u8 n=0,bad=0,kprev[8],k,i;u16 t;
 for(i=0;i<8;++i)kprev[i]=255;
 pw_draw(buf,0,0);
 for(;;) {
  t=video_clock();while(video_clock()==t){}
  poll_input();raw_dx=raw_dy=0;raw_latched=0;
  k=pw_key(kprev);
  if(!k)continue;
  if(k==27)return 0;
  if(k==8) {if(n)--n;bad=0;}
  else if(k==13) {
   if(n==6) {buf[6]=0;if(pw_parse(buf))return 1;bad=1;}
   else bad=1;
  } else if(n<6) {buf[n++]=(c8)k;bad=0;}
  pw_draw(buf,n,bad);
 }
}
/* 1 if a write/read test at the end of the SRAM works (and then restores the old contents). */
u8 sram_probe(void) __banked {
 u8 a,b,t[2],keep[2];
 sram_io(0,0x1FF0,keep,2);
 t[0]=0xA5;t[1]=0x5A;sram_io(1,0x1FF0,t,2);sram_io(0,0x1FF0,t,2);a=(t[0]==0xA5 && t[1]==0x5A);
 t[0]=0x5A;t[1]=0xA5;sram_io(1,0x1FF0,t,2);sram_io(0,0x1FF0,t,2);b=(t[0]==0x5A && t[1]==0xA5);
 if(a&&b)sram_io(1,0x1FF0,keep,2);
 return a&&b;
}
/* ---- Cartridge SRAM save (when the mapper has one, see sram_probe): options and the next mission of each campaign. 8 bytes at 0 and a copy at 16:
 * 'K','W',version,options (music, effects, volume-1, language), progress humans, progress Unburied, checksum. ---- */
static u8 sv_chk(const u8* b) {return (u8)(b[0]+b[1]+b[2]+b[3]+b[4]+b[5]+0x5A);}
void save_write(void) __banked {
 u8 b[8];
 if(!sram_ok)return;
 b[0]='K';b[1]='W';b[2]=1;b[3]=(u8)(opt_music|(opt_sfx<<1)|((opt_vol-1)<<2)|(lang<<4));b[4]=sv_prog[0];b[5]=sv_prog[1];b[6]=sv_chk(b);b[7]=0;
 sram_io(1,0,b,8);sram_io(1,16,b,8);sv_have=1;
}
void save_boot(void) __banked {
 u8 b[8],c;
 if(!sram_ok)return;
 for(c=0;c<2;++c) {
  sram_io(0,c?16:0,b,8);
  if(b[0]=='K' && b[1]=='W' && b[2]==1 && b[6]==sv_chk(b) && b[4]<8 && b[5]<8) {
   opt_music=b[3]&1;opt_sfx=(b[3]>>1)&1;opt_vol=(u8)(((b[3]>>2)&3)+1);lang=(b[3]>>4)&3;sv_prog[0]=b[4];sv_prog[1]=b[5];sv_have=1;return;
  }
 }
}
void save_progress(void) __banked {
 u8 m=mission_n>7?7:mission_n;
 if(m>sv_prog[side])sv_prog[side]=m;
 save_write();
}
/* Option lines are built from label + value; without an MSX-MUSIC chip only a notice and "back" are offered. */
static void opt_line(c8* o,u8 i) {
 const c8* l;u8 k=0;
 o[0]=0;
 if(i==3) {l=tr(TXT_OPT_BACK);while(*l && k<22)o[k++]=*l++;o[k]=0;return;}
 if(!fm_found) {if(i==0){l=tr(TXT_OPT_NOFM);while(*l && k<22)o[k++]=*l++;o[k]=0;}return;}
 l=tr(i==0?TXT_OPT_MUSIC:i==1?TXT_OPT_SFX:TXT_OPT_VOLUME);while(*l && k<12)o[k++]=*l++;
 while(k<11)o[k++]=' '; /* values in one column */
 if(i==2) {o[k++]='0'+opt_vol;}
 else {l=tr((i==0?opt_music:opt_sfx)?TXT_OPT_ON:TXT_OPT_OFF);while(*l && k<22)o[k++]=*l++;}
 o[k]=0;
}
/* state 1 main, 2 language, 3 options */
static void draw_items(u8 state,u8 n,u8 sel) {
 u8 i;c8 line[24];
 band_clear();
 if(state==3) {c8 pw[8],lb[16];u8 k=0;const c8* l=tr(TXT_PW_LABEL);pw_make(pw,side,mission_n);while(*l && k<8)lb[k++]=*l++;lb[k++]=' ';for(i=0;i<6;++i)lb[k++]=pw[i];lb[k]=0;video_text(72,168,lb);}
 for(i=0;i<n;++i) {
  video_text(72,ITEM_Y+i*8,i==sel?"*":" ");
  if(state==3) {opt_line(line,i);video_text(88,ITEM_Y+i*8,line);}
  else if(state==4)video_text(88,ITEM_Y+i*8,tr(i?TXT_CAMP_UNDEAD:TXT_CAMP_HUMANS));
  else if(state==5) { /* saved games: each campaign with its next mission, or the password entry */
   if(i==2)video_text(88,ITEM_Y+i*8,tr(TXT_PW_LABEL));
   else {c8 ln[24];u8 k=0;const c8* l=tr(i?TXT_CAMP_UNDEAD:TXT_CAMP_HUMANS);while(*l && k<14)ln[k++]=*l++;ln[k++]=' ';ln[k++]=(c8)('1'+sv_prog[i]);ln[k++]='/';ln[k++]='8';ln[k]=0;video_text(88,ITEM_Y+i*8,ln);}
  }
  else video_text(88,ITEM_Y+i*8,tr(state==1?(i==0?TXT_NEW_GAME:i==1?TXT_MENU_CONTINUE:i==2?TXT_OPTIONS:TXT_LANGUAGE):(u8)(TXT_LANG_PT+i)));
 }
}
static void sound_changed(u8 what) { /* 0 music switch, 1 volume */
 if(what==0) {if(opt_music) {music_cur=255;music_play(SONG_TITLE);} else music_stop();}
 else if(music_cur!=255) {u8 c=music_cur;music_cur=255;music_play(c);}
}
static void opt_change(u8 item,i8 dir) { /* dir: +1/-1 from the arrows, 0 = activate */
 if(!fm_found && item<3)return;
 if(item==0) {opt_music^=1;sound_changed(0);}
 else if(item==1) {opt_sfx^=1;if(opt_sfx)sfx_play(SFX_CONFIRM);}
 else if(item==2) {
  if(dir>=0)opt_vol=opt_vol>=4?1:opt_vol+1;else opt_vol=opt_vol<=1?4:opt_vol-1;
  sound_changed(1);sfx_play(SFX_CLICK);
 }
 save_write();
}
void menu_run(void) __banked {
 u8 state=0,sel=0,prev=0,dirty=1,n;
 u16 t;
 if(menu_auto)return;
 for(;;) {
  u8 k,edge,click,moved;
  if(dirty) {
   if(state==0)draw_title();
   else if(state==1)draw_items(1,4,sel);
   else if(state==3)draw_items(3,4,sel);
   else if(state==4)draw_items(4,2,sel);
   else if(state==5)draw_items(5,3,sel);
   else draw_items(2,LANGS,sel);
   dirty=0;
  }
  t=video_clock();while(video_clock()==t){}
  poll_input();
  moved=(raw_dx||raw_dy);
  {i16 x=(i16)mouse_x+raw_dx,y=(i16)mouse_y+raw_dy;raw_dx=raw_dy=0;
   if(x<0)x=0;if(x>248)x=248;if(y<0)y=0;if(y>204)y=204;mouse_x=(u8)x;mouse_y=(u8)y;}
  click=(raw_latched&2)?1:0;raw_latched=0;
  k=(KP(KEY_UP)?1:0)|(KP(KEY_DOWN)?2:0)|((KP(KEY_RET)||KP(KEY_SPACE))?4:0)|(KP(KEY_ESC)?8:0)|(KP(KEY_LEFT)?16:0)|(KP(KEY_RIGHT)?32:0);
  edge=k&~prev;prev=k;
  if(state==0) {
   if((edge&4)||click){state=1;sel=0;dirty=1;}
   continue;
  }
  n=(state==1)?4:(state==3)?4:(state==4)?2:(state==5)?3:LANGS;
  if(edge&1){sel=sel?sel-1:n-1;dirty=1;}
  if(edge&2){sel=(sel+1>=n)?0:sel+1;dirty=1;}
  if(moved && mouse_y>=ITEM_Y && mouse_y<ITEM_Y+n*8) {u8 h=(u8)((mouse_y-ITEM_Y)>>3);if(h!=sel){sel=h;dirty=1;}}
  if(state==3 && (edge&48) && sel<3) {opt_change(sel,(edge&16)?-1:1);dirty=1;}
  if((edge&4)||(click && mouse_y>=ITEM_Y && mouse_y<ITEM_Y+n*8)) {
   if(state==1) {
    if(sel==0){state=4;sel=side;}
    else if(sel==1) {if(sram_ok && sv_have){state=5;sel=0;} else {if(pw_enter()){save_write();return;}sel=1;}}
    else if(sel==2){state=3;sel=0;}
    else {state=2;sel=lang;}
    dirty=1;
   } else if(state==5) {
    if(sel<2){side=sel;mission_n=sv_prog[sel];return;}
    if(pw_enter()){save_write();return;}
   } else if(state==4) {side=sel;return;
   } else if(state==3) {
    if(sel==3){state=1;sel=1;}
    else opt_change(sel,0);
    dirty=1;
   } else {lang=sel;save_write();state=1;sel=3;dirty=1;}
  }
  if((edge&8) && state>=2){sel=(state==4)?0:(state==5)?1:(state==3)?2:3;state=1;dirty=1;}
 }
}
/* Victory / defeat screen: the picture of the side being played (side 0 humans, 1 the Unburied), a headline and the next step.
 * Returns 1 next mission, 2 retry, 3 back to the title (after the last mission the end-of-campaign picture comes first);
 * 0 if the game state was cleared meanwhile (tests): the screen is removed and play continues. */
u8 end_screen(void) __banked {
 u8 code=game_over,id,prev=1,last=(u8)(mission_n+1>=mission_total),hint;
 u16 t;
 id=(code==1)?(side?SCR_VICTORY_UNDEAD:SCR_VICTORY_HUMAN):(side?SCR_DEFEAT_UNDEAD:SCR_DEFEAT_HUMAN);
 hint=(code==1)?(last?TXT_END_MENU:TXT_END_NEXT):TXT_END_RETRY;
 end_show(id);
 video_text(128-(u8)(slen(tr(code==1?TXT_END_VICTORY:TXT_END_DEFEAT))*4),176,tr(code==1?TXT_END_VICTORY:TXT_END_DEFEAT));
 video_text(128-(u8)(slen(tr(hint))*4),192,tr(hint));
 if(!(code==1 && last)) { /* password of the mission that starts next (retry: the same one) */
  c8 pw[8],lb[16];u8 k=0,i;const c8* l=tr(TXT_PW_LABEL);
  pw_make(pw,side,code==1?mission_n+1:mission_n);
  while(*l && k<8)lb[k++]=*l++;lb[k++]=' ';for(i=0;i<6;++i)lb[k++]=pw[i];lb[k]=0;
  video_text(128-(u8)(k*4),184,lb);
 }
 for(;;) {
  u8 k;
  t=video_clock();while(video_clock()==t){}
  poll_input();
  raw_dx=raw_dy=0;raw_latched=0;
  k=KP(KEY_RET)?1:0;
  if(KP(KEY_ESC))return 3;
  if(k && !prev) {
   if(code==2)return 2;
   if(!last)return 1;
   /* the campaign is complete: the closing picture, then the title */
   end_show(side?SCR_END_UNDEAD:SCR_END_HUMAN);
   video_text(128-(u8)(slen(tr(TXT_END_CAMPAIGN))*4),176,tr(TXT_END_CAMPAIGN));
   video_text(128-(u8)(slen(tr(TXT_END_MENU))*4),192,tr(TXT_END_MENU));
   prev=1;
   for(;;) {
    t=video_clock();while(video_clock()==t){}
    poll_input();raw_dx=raw_dy=0;raw_latched=0;
    k=KP(KEY_RET)?1:0;
    if(k && !prev)return 3;
    prev=k;
   }
  }
  prev=k;
  if(game_over!=code) {end_hide();video_hud_band();hud_init();hud_dirty=3;return 0;}
 }
}
