#include "../shared.h"
#include "../music_data.h"
/* Song selection. Every song starts at (song_bank, song_ptr) and its loop returns there. Each mission has its own calm/battle pair
 * (ids SONG_MISSION0 + ((side*8+mission)*2 + battle)); the other songs (title, victory, defeat, end) are per side. */
typedef struct {u8 on,delay,bank,lbank;u16 ptr,lptr;} MStream;
extern MStream ms;extern u8 music_cur,music_real;
void music_play(u8 id) __banked {
 u8 r=(u8)(id+(side?SONG_SIDE_STEP:0));
 if((id==SONG_CALM || id==SONG_BATTLE) && mission_n<8)r=(u8)(SONG_MISSION0+((((u8)(side<<3))|mission_n)<<1)+(id==SONG_BATTLE));
 if(!fm_ok || !opt_music || (id==music_cur && r==music_real))return;
 __asm di __endasm;
 music_cur=id;music_real=r;ms.on=0;ms.delay=0;ms.bank=song_bank[r];ms.ptr=song_ptr[r];ms.lbank=ms.bank;ms.lptr=ms.ptr;ms.on=1;
 __asm ei __endasm;
}
