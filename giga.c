
#include <stdlib.h>
#include <string.h>

#include <stdlib.h>
#include <string.h>

// include NESLIB header
#include "neslib.h"

// include CC65 NES Header (PPU)
#include <nes.h>

// link the pattern table into CHR ROM
//#link "chr_generic.s"

// BCD arithmetic support
#include "bcd.h"
//#link "bcd.c"

// VRAM update buffer
#include "vrambuf.h"

unsigned char sprid;

unsigned char player_x = 120;
unsigned char player_y = 150;
#define LASER_TILE  0x01 
unsigned char enemy_x = 120;
unsigned char enemy_y = 40;
unsigned int game_timer = 0;       
unsigned char enemy_fire_timer = 0;
unsigned char enemy_fire_delay = 60;
unsigned char beam_speed = 1;    
unsigned int beam_timer = 0;   
unsigned int game_time = 0;  
unsigned char lx;
unsigned char ly;
unsigned char px;
unsigned char py;
unsigned char bx;
unsigned char by;
unsigned char pan;
//#link "vrambuf.c"

/*{pal:"nes",layout:"nes"}*/
const char PALETTE[32] = { 
  0x0F,			// screen color

  0x18,0x1A,0x10,0x00,	// background palette 0
  0x1C,0x20,0x2C,0x00,	// background palette 1
  0x00,0x10,0x20,0x00,	// background palette 2
  0x06,0x16,0x26,0x00,   // background palette 3

  0x18,0x1A,0x10,0x00,	// sprite palette 0
  0x11,0x21,0x30,0x00,	// sprite palette 1
  0x06,0x16,0x20,0x00,	// sprite palette 2
  0x0D,0x27,0x2A	// sprite palette 3
};
unsigned char rip[4] = {
  
  0xe4,0xe6,0xe5,0xe7,
};
// setup PPU and tables
void setup_graphics() {
  // clear sprites
  oam_clear();
  // set palette colors
  pal_all(PALETTE);
}


#define MAX_LASERS 4
typedef struct {
    unsigned char x;
    unsigned char y;
    unsigned char active; 
    char dir;
} Laser;

Laser lasers[MAX_LASERS];


void spawn_laser(void);

void update_lasers(void);
void draw_sprites(void);
void bad(void);
void update_beams(void);
void draw_sprites_beam(void);
void spawn_beam(unsigned char x, unsigned char y);
#define MAX_BEAMS 4

struct Beam {
  unsigned char active;
  unsigned char x;
  unsigned char y;
};

struct Beam beams[MAX_BEAMS];

unsigned char rand8_seed = 123; 

unsigned char rand8(void) {
  rand8_seed = (rand8_seed >> 1) ^ (-(rand8_seed & 1u) & 0xB8u);
  return rand8_seed;
}


void init(void){
    memset(lasers, 0, sizeof(lasers));
}

void main(void)
{
  unsigned char frame_count = 0;
  unsigned char enemy_x = 100, enemy_y = 50;
  int start = 0;
  unsigned char pad_now;
  unsigned char pad_last;
  unsigned char pad;
  setup_graphics();
  ppu_on_all();
  while(1) {
    	game_time++;
    	ppu_wait_nmi();
    	update_beams();
        pad_last = pad_now;
    	pad = pad_poll(0);
    	pad_now = pad_poll(0);
    	if ((pad & PAD_UP) && (start != 3)) {
          player_y-=5;
   	}
    	if ((pad & PAD_LEFT) && (start != 3)) {
          player_x-=5;
   	}
    	if ((pad & PAD_RIGHT) && (start != 3)) {
          player_x+=5;
   	}
    	if ((pad & PAD_DOWN) && (start != 3)) {
          player_y+=5;
   	}
    if (player_x < 5) player_x = 5;
if (player_x > 240) player_x = 240; 
if (player_y < 5) player_y = 5;
if (player_y > 224) player_y = 224;
     	if((pad_now & PAD_A) && !(pad_last & PAD_A)){
          spawn_laser();
    	}
    	if((pad_now & PAD_START) && !(pad_last & PAD_START)){
          beam_speed = 1;
          rip[0] = 0xe4;
            rip[1] = 0xe6;
            rip[2] = 0xe5;
            rip[3] = 0xe7;
          ppu_off();         
    vram_adr(NTADR_A(12, 14)); 
    vram_write("         ", 9); 
	ppu_on_all();
          spawn_laser();
          start = 1;
    	}
        if(start == 1){
         
          if(game_time % 300 == 0 && beam_speed < 100){
      	    beam_speed++;
    	  }
          
          
          if(frame_count % 30 == 0){
      	    spawn_beam(enemy_x + 4, enemy_y + 8); 
            
    	  }
          if (abs(px - bx) < 16 && abs(py - by) < 16) {
            
            rip[0] = 0xc4;
            rip[1] = 0xc6;
            rip[2] = 0xc5;
            rip[3] = 0xc7;
            ppu_off();                  
    vram_adr(NTADR_A(12, 14));  
    vram_write("GAME OVER", 9); 
    ppu_on_all(); 
            
    	    start = 3;
            
            
	  }
          if (abs(lx - bx) < 6 && abs(ly - by) < 8) {
    	    pan = 1;
	  }else{
            pan = 0;
          }

        }
    
    	 
    	update_lasers();
    	update_beams();
    	oam_clear();
    	draw_sprites();
    	
    
    
    	vrambuf_flush();
        ppu_wait_frame();
    ++frame_count;
    	
    
  }
}

void spawn_laser(void){
    unsigned char i;
    for(i=0; i<MAX_LASERS; ++i){
        if(!lasers[i].active){
            lasers[i].active = 1;
            lasers[i].x = player_x + 4; 
            lasers[i].y = player_y - 8;
            break;
        }
    }
}


void update_lasers(void){
    unsigned char i;
    for(i=0; i<MAX_LASERS; ++i){
        if(lasers[i].active){
            if(lasers[i].y > 2){
                lasers[i].y -= 4; 
            } else {
                lasers[i].active = 0;
            }
        }
    }
}

void draw_sprites(void){
    unsigned char i;
    sprid = 0;


    sprid = oam_spr(player_x,   player_y-8,   rip[0], 0, sprid); 
    sprid = oam_spr(player_x+8,player_y-8,   rip[1], 0, sprid); 
    sprid = oam_spr(player_x,   player_y,   rip[2], 0, sprid); 
    sprid = oam_spr(player_x+8,player_y,   rip[3], 0, sprid); 
  	px = player_x;
  	py = player_y;

    for(i=0; i<MAX_LASERS; ++i){
        if(lasers[i].active){
            sprid = oam_spr(lasers[i].x, lasers[i].y, LASER_TILE, 1,sprid);
          lx = lasers[i].x;
          ly = lasers[i].y;
        }
    }
  for(i = 0; i < MAX_BEAMS; ++i){
    if(beams[i].active){
      sprid = oam_spr(beams[i].x, beams[i].y-8, 0xD4, 2,sprid); 
      sprid = oam_spr(beams[i].x+8, beams[i].y-8, 0xD6, 2,sprid);
      sprid = oam_spr(beams[i].x, beams[i].y, 0xD5, 2,sprid);
      sprid = oam_spr(beams[i].x+8, beams[i].y, 0xD7, 2,sprid);
      by = beams[i].y;
      bx = beams[i].x;
    }
  }
  
}


void update_beams() {
  unsigned char i;
  for(i = 0; i < MAX_BEAMS; ++i) {
    if(beams[i].active) {
      beams[i].y += beam_speed; 
      if(beams[i].y > 240) {
        beams[i].active = 0;
      }
      if(pan == 1){
        beams[i].active = 0;
      }
    }
  }
}

void spawn_beam(unsigned char x, unsigned char y) {
  unsigned char i;
  for(i = 0; i < MAX_BEAMS; ++i) {
    if(!beams[i].active) {
      x = (rand8() % 240);
      beams[i].active = 1;
      beams[i].x = x;
      beams[i].y = y;
      break;
    }
  }
}
