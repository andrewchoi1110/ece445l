// LCD.c
// Rubayat Areen, Andrew Choi
// Digital + Analog Clock UI (no floats)

#include <stdint.h>
#include "../inc/ST7735.h"
#include "Clock.h"
#include "LCD.h"

static uint16_t BG = ST7735_BLACK;
static uint16_t FG = ST7735_WHITE;


// 0 = 12 o'clock, increases clockwise
static const int8_t dx60[60] = {
   0,  3,  6,  9, 12, 15, 18, 20, 22, 24, 26, 27, 29, 29, 30, 30, 30, 29, 29, 27,
  26, 24, 22, 20, 18, 15, 12,  9,  6,  3,  0, -3, -6, -9,-12,-15,-18,-20,-22,-24,
 -26,-27,-29,-29,-30,-30,-30,-29,-29,-27,-26,-24,-22,-20,-18,-15,-12, -9, -6, -3
};

static const int8_t dy60[60] = {
 -30,-30,-29,-29,-27,-26,-24,-22,-20,-18,-15,-12, -9, -6, -3,  0,  3,  6,  9, 12,
  15, 18, 20, 22, 24, 26, 27, 29, 29, 30, 30, 30, 29, 29, 27, 26, 24, 22, 20, 18,
  15, 12,  9,  6,  3,  0, -3, -6, -9,-12,-15,-18,-20,-22,-24,-26,-27,-29,-29,-30
};

// ===================== Digital helpers =====================
static void draw2(uint8_t x, uint8_t y, uint8_t v){
  ST7735_SetCursor(x,y);
  if(v < 10) ST7735_OutChar('0');
  ST7735_OutUDec(v);
}

// ===================== Analog clock config =====================
// NOTE: 128x160 screen. Keep this big but not clipping.
#define CX  64
#define CY  110
#define R   46

// Face/background colors
static const uint16_t FACE_COL   = 0; // set in init (Color565 call)
static const uint16_t RING_COL   = 0; // set in init
static const uint16_t TICK_COL   = 0; // set in init
static const uint16_t TICK2_COL  = 0; // set in init
static const uint16_t NUM_COL    = 0; // set in init

static uint16_t FACE;
static uint16_t RING;
static uint16_t TICKH;
static uint16_t TICKM;
static uint16_t NUMC;

static int16_t phx, phy, pmx, pmy, psx, psy;
static uint8_t analog_inited = 0;

// Forward declarations (so C compiler is happy)
static void FillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
static void ThickHand(int16_t x0,int16_t y0,int16_t x1,int16_t y1,uint16_t c);
static void DrawFace(void);
static void DrawTextPixel(int16_t x, int16_t y, const char *s, uint16_t textColor, uint16_t bgColor, uint8_t size);

// Scale from base radius 30 table to any radius r2
static int16_t scale30(int8_t v, int16_t r2){
  int16_t num = (int16_t)v * r2;
  if(num >= 0) return (num + 15) / 30;
  else         return (num - 15) / 30;
}

// ===================== Public: LCD Init + Digital UI =====================
void LCD_Init(void){
  ST7735_InitR(INITR_REDTAB);
  LCD_SetTheme(0); 
}

void LCD_SetTheme(uint8_t white){
  BG = white ? ST7735_WHITE : ST7735_BLACK;
  FG = white ? ST7735_BLACK : ST7735_WHITE;

  ST7735_FillScreen(BG);

  // Clear label rows explicitly (using spaces) so old pixels don't remain
  ST7735_SetCursor(0,0); ST7735_OutString("                     ");
  ST7735_SetCursor(0,1); ST7735_OutString("                     ");
  ST7735_SetCursor(0,3); ST7735_OutString("                     ");

  // Now redraw labels
  ST7735_SetCursor(0,0); ST7735_OutString("Alarm Clock");
  ST7735_SetCursor(0,1); ST7735_OutString("Time:");
  ST7735_SetCursor(0,3); ST7735_OutString("Alarm:");

  analog_inited = 0;
  Analog_Init();
}

void Graphics_DrawTime(ClockTime t){
  ST7735_SetCursor(0,2);
  ST7735_OutString("            ");   // clear

  draw2(0,2,t.hour);
  ST7735_SetCursor(2,2); ST7735_OutChar(':');
  draw2(3,2,t.minute);
  ST7735_SetCursor(5,2); ST7735_OutChar(':');
  draw2(6,2,t.second);
}

void Graphics_DrawAlarm(ClockTime a, uint8_t armed){
  // Row 4: HH:MM + status
  ST7735_SetCursor(0,4);
  ST7735_OutString("            ");   // clear

  draw2(0,4,a.hour);
  ST7735_SetCursor(2,4); ST7735_OutChar(':');
  draw2(3,4,a.minute);

  ST7735_SetCursor(6,4);
  if(armed) ST7735_OutString("ARM");
  else      ST7735_OutString("OFF");
}

void Graphics_DrawStatus(const char *msg){
  ST7735_SetCursor(0,6);
  ST7735_OutString("                     ");
  ST7735_SetCursor(0,6);
  ST7735_OutString((char*)msg);
}

static void FillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color){
  int32_t rr = (int32_t)r*r;
  for(int16_t y = -r; y <= r; y++){
    int32_t yy = (int32_t)y*y;
    int16_t xMax = 0;
    while((int32_t)(xMax+1)*(xMax+1) <= (rr - yy)) xMax++;
    ST7735_DrawLine(x0 - xMax, y0 + y, x0 + xMax, y0 + y, color);
  }
}

static void DrawTextPixel(int16_t x, int16_t y, const char *s, uint16_t textColor, uint16_t bgColor, uint8_t size){
  while(*s){
    ST7735_DrawChar(x, y, *s, textColor, bgColor, size);
    x += 6*size;
    s++;
  }
}

static void DrawFace(void){
  // dark face
  FillCircle(CX, CY, R, FACE);

  // outer ring (points)
  for(uint8_t i=0;i<60;i++){
    int16_t x = CX + scale30(dx60[i], R);
    int16_t y = CY + scale30(dy60[i], R);
    ST7735_DrawPixel(x, y, RING);
  }

  // tick marks
  for(uint8_t i=0;i<60;i++){
    int16_t x1 = CX + scale30(dx60[i], (R-2));
    int16_t y1 = CY + scale30(dy60[i], (R-2));

    int16_t x2, y2;

    if((i % 5) == 0){
      // hour ticks longer/brighter
      x2 = CX + scale30(dx60[i], (R-12));
      y2 = CY + scale30(dy60[i], (R-12));
      ST7735_DrawLine(x1,y1,x2,y2, TICKH);
    }else{
      // minute ticks shorter
      x2 = CX + scale30(dx60[i], (R-7));
      y2 = CY + scale30(dy60[i], (R-7));
      ST7735_DrawLine(x1,y1,x2,y2, TICKM);
    }
  }

  // numbers 1..12
  // hour indices (0,5,10,...55) map to: 12,1,2,...11
  static const char *nums[12] = {"12","1","2","3","4","5","6","7","8","9","10","11"};

  for(uint8_t k=0; k<12; k++){
    uint8_t idx = (uint8_t)((k*5) % 60);

    // place numbers inside ring
    int16_t nx = CX + scale30(dx60[idx], (R-20));
    int16_t ny = CY + scale30(dy60[idx], (R-20));

    const char *s = nums[k];

    // center approx: 1-char ~6px wide, 2-char ~12px wide at size=1
    int16_t w = (s[1] ? 12 : 6);
    nx -= (w/2);
    ny -= 4; // half of 8px char height

    DrawTextPixel(nx, ny, s, NUMC, FACE, 1);
  }

  // center dot
  FillCircle(CX, CY, 2, ST7735_WHITE);
}

static void ThickHand(int16_t x0,int16_t y0,int16_t x1,int16_t y1,uint16_t c){
  ST7735_DrawLine(x0,y0,x1,y1,c);
  ST7735_DrawLine(x0+1,y0,x1+1,y1,c);
  ST7735_DrawLine(x0,y0+1,x1,y1+1,c);
}

// ===================== Public: Analog Init + Draw =====================
void Analog_Init(void){
  // choose colors
  FACE = ST7735_Color565(0, 0, 40);        // deep blue
  RING = ST7735_Color565(0, 120, 255);     // bright blue ring
  TICKH= ST7735_Color565(0, 255, 0);       // green hour ticks
  TICKM= ST7735_Color565(0, 150, 0);       // dimmer minute ticks
  NUMC = ST7735_Color565(0, 255, 0);       // numbers green

  DrawFace();

  // init previous endpoints to center
  phx = pmx = psx = CX;
  phy = pmy = psy = CY;

  analog_inited = 1;
}

void Analog_Draw(ClockTime t){
  if(!analog_inited) Analog_Init();

  // erase old hands (use face color so it blends)
  ThickHand(CX, CY, phx, phy, FACE);
  ThickHand(CX, CY, pmx, pmy, FACE);
  ST7735_DrawLine(CX, CY, psx, psy, FACE);

  // compute indices
  uint8_t s = (uint8_t)(t.second % 60);
  uint8_t m = (uint8_t)(t.minute % 60);
  uint8_t h = (uint8_t)(((t.hour % 12) * 5) + (t.minute / 12)); // smooth hour

  // lengths
  int16_t rH = R - 20;
  int16_t rM = R - 12;
  int16_t rS = R - 7;

  // endpoints
  int16_t hx = CX + scale30(dx60[h], rH);
  int16_t hy = CY + scale30(dy60[h], rH);

  int16_t mx = CX + scale30(dx60[m], rM);
  int16_t my = CY + scale30(dy60[m], rM);

  int16_t sx = CX + scale30(dx60[s], rS);
  int16_t sy = CY + scale30(dy60[s], rS);

  // draw hands (pretty colors)
  uint16_t PINK = ST7735_Color565(255, 80, 150);
  uint16_t SILV = ST7735_Color565(180, 180, 180);

  ThickHand(CX, CY, hx, hy, PINK);   // hour
  ThickHand(CX, CY, mx, my, PINK);   // minute
  ST7735_DrawLine(CX, CY, sx, sy, SILV);  // second

  // center dot to cover overlap
  FillCircle(CX, CY, 2, ST7735_WHITE);

  // save endpoints
  phx = hx; phy = hy;
  pmx = mx; pmy = my;
  psx = sx; psy = sy;
}