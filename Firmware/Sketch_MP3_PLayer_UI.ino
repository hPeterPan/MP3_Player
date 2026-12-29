#include <U8g2lib.h>
#include <SPI.h>

U8G2_SH1106_128X64_NONAME_F_4W_SW_SPI u8g2(U8G2_R0, /* clock=*/ 13, /* data=*/ 11, /* cs=*/ A2, /* dc=*/ A1, /* reset=*/ A0);

// Buttons: left and right move the selection, select activates it.
const int buttonLeft = 2;
const int buttonSelect = 3;
const int buttonRight = 4;

bool lastLeft = HIGH;
bool lastSelect = HIGH;
bool lastRight = HIGH;

// Two screens: the icon row (NAV) and the volume screen.
// want to add a start up screen eventually
enum Mode { MODE_NAV, MODE_VOLUME };
// Icon slots, left to right. Play and pause share one slot.
enum Slot { SLOT_PREV, SLOT_PLAY, SLOT_NEXT, SLOT_VOLUME, NUM_SLOTS };

Mode mode = MODE_NAV;
int selected = SLOT_PLAY;
bool needsRedraw = true;

// ---------- Player state ----------
// Later these come from the DFPlayer (readFileCounts, readCurrentFileNumber, etc.).
bool isPlaying = false;
int track = 1;
int trackCount = 5;
int volume = 15;               // the DFPlayer accepts 0 to 30
const int MAX_VOLUME = 30;

void playerTogglePlay() {
  isPlaying = !isPlaying;
  // later: if (isPlaying) dfplayer.start(); else dfplayer.pause();
}

void playerNext() {
  track = (track % trackCount) + 1;       // wraps from the last track to 1
  isPlaying = true;
  // later: dfplayer.next();
}

void playerPrev() {
  track = (track == 1) ? trackCount : track - 1;   // wraps from 1 to the last track
  isPlaying = true;
  // later: dfplayer.previous();
}

void playerSetVolume(int v) {
  volume = constrain(v, 0, MAX_VOLUME);
  // later: dfplayer.volume(volume);
}

// ---------- Button events ----------
void onLeft() {
  if (mode == MODE_NAV) {
    selected = (selected + NUM_SLOTS - 1) % NUM_SLOTS;   // wraps around
  } else {
    playerSetVolume(volume - 1);
  }
  needsRedraw = true;
}

void onRight() {
  if (mode == MODE_NAV) {
    selected = (selected + 1) % NUM_SLOTS;               // wraps around
  } else {
    playerSetVolume(volume + 1);
  }
  needsRedraw = true;
}

void onSelect() {
  if (mode == MODE_VOLUME) {
    mode = MODE_NAV;                                     // leave the volume screen
  } else {
    switch (selected) {
      case SLOT_PREV:   playerPrev(); break;
      case SLOT_PLAY:   playerTogglePlay(); break;
      case SLOT_NEXT:   playerNext(); break;
      case SLOT_VOLUME: mode = MODE_VOLUME; break;       // open the volume screen
    }
  }
  needsRedraw = true;
}

// ---------- Drawing ----------
void drawCentered(int y, const char* text) {
  int w = u8g2.getStrWidth(text);
  u8g2.drawStr((128 - w) / 2, y, text);
}

// Each icon is drawn from shapes, centered on (cx, cy). Adjust the offsets to taste.
void drawIcon(int slot, int cx, int cy) {
  switch (slot) {
    case SLOT_PREV:
      u8g2.drawBox(cx - 7, cy - 6, 2, 12);
      u8g2.drawTriangle(cx + 6, cy - 6, cx + 6, cy + 6, cx - 4, cy);
      break;
    case SLOT_PLAY:
      if (isPlaying) {                                   // show pause while playing
        u8g2.drawBox(cx - 6, cy - 6, 4, 12);
        u8g2.drawBox(cx + 2, cy - 6, 4, 12);
      } else {                                           // show play while paused
        u8g2.drawTriangle(cx - 5, cy - 7, cx - 5, cy + 7, cx + 7, cy);
      }
      break;
    case SLOT_NEXT:
      u8g2.drawTriangle(cx - 6, cy - 6, cx - 6, cy + 6, cx + 4, cy);
      u8g2.drawBox(cx + 5, cy - 6, 2, 12);
      break;
  }
}

void drawNavScreen() {
  const int cy = 26;
  for (int i = 0; i < 3; i++) {
    int cx = 32 + i * 32;                                // four slots, 32 pixels wide each
    drawIcon(i, cx, cy);
    if (i == selected) {
      u8g2.drawRFrame(cx - 14, cy - 14, 28, 28, 5);      // the selection bubble
    }
  }

  // small vol
  u8g2.drawStr(108, 10, "VOL");
  if (selected == SLOT_VOLUME)
  {
    u8g2.drawFrame(106,0,22,13);
  }


  char line[20];
  snprintf(line, sizeof(line), "Track %d/%d", track, trackCount);
  drawCentered(51, line);
  drawCentered(61, isPlaying ? "Playing" : "Paused");
}

void drawVolumeScreen() {
  drawCentered(14, "Volume");
  u8g2.drawFrame(14, 24, 100, 12);
  u8g2.drawBox(16, 26, (96 * volume) / MAX_VOLUME, 8);
  char line[12];
  snprintf(line, sizeof(line), "%d/%d", volume, MAX_VOLUME);
  drawCentered(54, line);
}

void drawScreen() {
  u8g2.clearBuffer();
  if (mode == MODE_NAV) {
    drawNavScreen();
  } else {
    drawVolumeScreen();
  }
  u8g2.sendBuffer();
}

// ---------- Arduino entry points ----------
void setup() {
  Serial.begin(9600);
  u8g2.begin();
  u8g2.setFont(u8g2_font_6x10_tr);
  pinMode(buttonLeft, INPUT_PULLUP);
  pinMode(buttonSelect, INPUT_PULLUP);
  pinMode(buttonRight, INPUT_PULLUP);
  delay(200);                          // let the pins and 5V settle
  lastLeft = digitalRead(buttonLeft);  // start from the real state
  lastSelect = digitalRead(buttonSelect);
  lastRight = digitalRead(buttonRight);
  //add startup screen method here
}

void loop() {
  bool left = digitalRead(buttonLeft);
  bool select = digitalRead(buttonSelect);
  bool right = digitalRead(buttonRight);

  if (lastLeft == HIGH && left == LOW) onLeft();
  if (lastSelect == HIGH && select == LOW) onSelect();
  if (lastRight == HIGH && right == LOW) onRight();

  if (needsRedraw) {
    drawScreen();
    needsRedraw = false;
  }

  lastLeft = left;
  lastSelect = select;
  lastRight = right;
  delay(30);                           // short pause also helps debounce the buttons
}