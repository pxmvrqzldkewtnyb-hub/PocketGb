#include <gb/gb.h>
#include <stdio.h>
#include <string.h>

#define MAX_NOTE 31
#define W 16
#define H 10

static UINT8 menu_pos = 0;
static UINT8 speed_mode = 0;
static char note[MAX_NOTE + 1] = "";
static const char alphabet[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?-";
static UINT8 letter_pos = 0;
static UINT8 note_len = 0;

static void wait_release(void) {
    while (joypad()) wait_vbl_done();
}
static UINT8 wait_key(void) {
    UINT8 k;
    do { wait_vbl_done(); k = joypad(); } while (!k);
    wait_release();
    return k;
}
static void header(const char *name) {
    cls();
    gotoxy(0,0); printf("POCKETDESK");
    gotoxy(0,1); printf("--------------------");
    gotoxy(0,2); printf("%s", name);
}
static void back_hint(void) {
    gotoxy(0,17); printf("B: BACK");
}
static void show_menu(void) {
    static const char *items[] = {
        "CLOCK", "NOTES", "SNAKE", "STOPWATCH",
        "COUNTER", "SETTINGS", "ABOUT"
    };
    UINT8 i;
    header("MAIN MENU");
    for (i=0; i<7; i++) {
        gotoxy(1,4+i*2);
        printf("%c %s", (i==menu_pos)?'>':' ', items[i]);
    }
    gotoxy(0,17); printf("UP/DN MOVE  A OPEN");
}
static void clock_app(void) {
    UINT16 frames = 0;
    UINT16 seconds = 0;
    UINT8 key;
    while (1) {
        header("CLOCK");
        gotoxy(2,6); printf("SESSION CLOCK");
        gotoxy(4,9); printf("%02u:%02u:%02u",
            (UINT16)(seconds/3600), (UINT16)((seconds/60)%60),
            (UINT16)(seconds%60));
        gotoxy(1,13); printf("TIME SINCE POWER ON");
        back_hint();
        key = joypad();
        if (key & J_B) { wait_release(); return; }
        wait_vbl_done();
        frames++;
        if (frames >= 60) { frames=0; seconds++; }
    }
}
static void notes_app(void) {
    UINT8 key;
    UINT8 oldletter;
    note_len = strlen(note);
    while (1) {
        header("NOTES");
        gotoxy(0,4); printf("NOTE (RAM ONLY):");
        gotoxy(0,6); printf("%s", note);
        gotoxy(0,9); printf("CHAR: [%c]", alphabet[letter_pos]);
        gotoxy(0,11); printf("LEFT/RIGHT: CHAR");
        gotoxy(0,12); printf("A: ADD  B: DELETE");
        gotoxy(0,13); printf("START: CLEAR NOTE");
        gotoxy(0,17); printf("SELECT: EXIT");
        key = wait_key();
        if (key & J_SELECT) return;
        if (key & J_LEFT) {
            if (letter_pos) letter_pos--;
            else letter_pos = sizeof(alphabet)-2;
        } else if (key & J_RIGHT) {
            letter_pos++;
            if (letter_pos >= sizeof(alphabet)-1) letter_pos=0;
        } else if (key & J_A) {
            if (note_len < MAX_NOTE) {
                note[note_len++] = alphabet[letter_pos];
                note[note_len] = 0;
            }
        } else if (key & J_B) {
            if (note_len) note[--note_len] = 0;
            else return;
        } else if (key & J_START) {
            note_len = 0; note[0] = 0;
        }
    }
}
static void snake_app(void) {
    UINT8 sx[64], sy[64], len=3, dir=1, alive=1;
    UINT8 foodx=10, foody=5, i, key, tick=0;
    UINT16 score=0;
    sx[0]=5; sy[0]=5; sx[1]=4; sy[1]=5; sx[2]=3; sy[2]=5;
    while (alive) {
        header("SNAKE");
        gotoxy(0,3); printf("SCORE:%u  A:PAUSE", score);
        for (i=0;i<H;i++) {
            gotoxy(2,5+i);
            for (key=0;key<W;key++) {
                UINT8 c='.';
                if (key==foodx && i==foody) c='*';
                for (UINT8 j=0;j<len;j++)
                    if (sx[j]==key && sy[j]==i) c=(j==0)?'O':'o';
                putchar(c);
            }
        }
        gotoxy(0,17); printf("D-PAD MOVE  B EXIT");
        key=joypad();
        if (key & J_B) { wait_release(); return; }
        if (key & J_A) {
            wait_release();
            gotoxy(3,9); printf("PAUSED");
            while (!(joypad() & J_A) && !(joypad() & J_B)) wait_vbl_done();
            wait_release();
        }
        if ((key & J_LEFT) && dir!=1) dir=3;
        else if ((key & J_RIGHT) && dir!=3) dir=1;
        else if ((key & J_UP) && dir!=2) dir=0;
        else if ((key & J_DOWN) && dir!=0) dir=2;
        if (++tick < (speed_mode?3:6)) { wait_vbl_done(); continue; }
        tick=0;
        for (i=len;i>0;i--) { sx[i]=sx[i-1]; sy[i]=sy[i-1]; }
        if (dir==0) sy[0]--;
        else if (dir==1) sx[0]++;
        else if (dir==2) sy[0]++;
        else sx[0]--;
        if (sx[0]>=W || sy[0]>=H) alive=0;
        for (i=1;i<len;i++) if (sx[0]==sx[i] && sy[0]==sy[i]) alive=0;
        if (sx[0]==foodx && sy[0]==foody) {
            if (len<63) len++;
            score+=10;
            foodx=(foodx+7)%W; foody=(foody+3)%H;
        }
        wait_vbl_done();
    }
    header("GAME OVER");
    gotoxy(3,7); printf("SCORE: %u",score);
    gotoxy(1,10); printf("PRESS ANY KEY");
    wait_key();
}
static void stopwatch_app(void) {
    UINT16 frames=0, seconds=0;
    UINT8 running=0, key;
    while (1) {
        header("STOPWATCH");
        gotoxy(3,7); printf("%02u:%02u", seconds/60, seconds%60);
        gotoxy(1,11); printf("A: START / PAUSE");
        gotoxy(1,13); printf("START: RESET");
        back_hint();
        key=joypad();
        if (key & J_B) { wait_release(); return; }
        if (key & J_A) { wait_release(); running=!running; }
        if (key & J_START) { wait_release(); seconds=0; frames=0; running=0; }
        wait_vbl_done();
        if (running && ++frames>=60) { frames=0; seconds++; }
    }
}
static void counter_app(void) {
    UINT16 count=0;
    UINT8 key;
    while (1) {
        header("COUNTER");
        gotoxy(5,7); printf("%u",count);
        gotoxy(1,11); printf("A: +1  B: -1");
        gotoxy(1,13); printf("START: RESET");
        gotoxy(0,17); printf("SELECT: BACK");
        key=wait_key();
        if (key & J_SELECT) return;
        if (key & J_A && count<65535) count++;
        if (key & J_B && count) count--;
        if (key & J_START) count=0;
    }
}
static void settings_app(void) {
    UINT8 key;
    while (1) {
        header("SETTINGS");
        gotoxy(1,6); printf("SNAKE SPEED");
        gotoxy(2,9); printf("%s",speed_mode?"FAST":"NORMAL");
        gotoxy(1,12); printf("LEFT/RIGHT: CHANGE");
        back_hint();
        key=wait_key();
        if (key & J_B) return;
        if (key & (J_LEFT|J_RIGHT)) speed_mode=!speed_mode;
    }
}
static void about_app(void) {
    header("ABOUT");
    gotoxy(0,5); printf("POCKETDESK GB");
    gotoxy(0,7); printf("A TINY HANDHELD");
    gotoxy(0,8); printf("TOOLBOX.");
    gotoxy(0,11); printf("CLOCK IS A SESSION");
    gotoxy(0,12); printf("TIMER, NOT RTC.");
    gotoxy(0,14); printf("NOTES RESET ON POWER");
    gotoxy(0,15); printf("OFF.");
    back_hint();
    wait_key();
}
void main(void) {
    UINT8 key;
    DISPLAY_ON;
    SHOW_BKG;
    while (1) {
        show_menu();
        key=wait_key();
        if (key & J_UP) { if (menu_pos) menu_pos--; }
        else if (key & J_DOWN) { if (menu_pos<6) menu_pos++; }
        else if (key & J_A) {
            if (menu_pos==0) clock_app();
            else if (menu_pos==1) notes_app();
            else if (menu_pos==2) snake_app();
            else if (menu_pos==3) stopwatch_app();
            else if (menu_pos==4) counter_app();
            else if (menu_pos==5) settings_app();
            else about_app();
        }
    }
}
