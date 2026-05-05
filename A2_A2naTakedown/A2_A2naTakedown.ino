/**
 * Feel free to modify this template for your OLED prototype
 *
 * See: https://makeabilitylab.github.io/physcomp/advancedio/oled.html
 * 
 * Adafruit Gfx Library:
 * https://learn.adafruit.com/adafruit-gfx-graphics-library/overview 
 *
 * Adafruit OLED tutorials:
 * https://learn.adafruit.com/monochrome-oled-breakouts
 *  
 * By Jon E. Froehlich
 * @jonfroehlich
 * http://makeabilitylab.io
 *
 */

// #include <SPI.h> Uncomment this if you use SPI
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL343.h>


// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
#define OLED_RESET     4
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 _display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Declaration for ADXL343 accelerometer
Adafruit_ADXL343 accel = Adafruit_ADXL343(12345);

// Piezo tune
const int notes[] PROGMEM = {277, 233, 277, 349};
const int durations[] PROGMEM = {300, 150, 150, 600};
unsigned long noteStart = 0;
uint8_t currentNote = 0;

// Constants
#define TITLE "A2NA FISH"
#define ACCEL_TRIGGER 15
const int PIEZO_PIN = 5;
const int VIBRO_PIN = 6;

enum GameState {
  BOOTUP,
  MENU,
  FISHING,
  CAUGHT,
  ESCAPED,
};

GameState _gameState = BOOTUP;
uint8_t _rodPullDir = 0;  // 0 = idle, 1 = up, 2 = right, 3 = left
uint8_t _fishPullDir = 0;  // 0 = idle, 1 = up, 2 = right, 3 = left
uint8_t _catchValue = 0;  // how "caught" the fish is (0 - 10), 10 -> catch
uint8_t _lineTension = 0;  // how tense the line is (0 - 5), 5 -> line break
unsigned long _fishPullStart = 0;  // when to start pull
unsigned long _fishPullEnd = 0;  // when pull period ends
unsigned long _correctTime = 0;
unsigned long _incorrectTime = 0;
int _fishWeight = 0;

void setup() {
  Serial.begin(9600); // Just for debugging

  // Accelerometer setup
  accel.begin();  // default 0x53
  accel.setRange(ADXL343_RANGE_16_G);

  // The following line of code is just for initialization. You will
  // not need to change it but providing some details below.
  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  // If you look at the source (Adafruit_SSD1306.cpp), you'll see that
  // the first parameter is the VCC selection and that, for most cases, you should pass
  // SSD1306_SWITCHCAPVCC
  // And the second parameter is the I2C address of corresponding SSD1306 display
  // Note: if you wire this up with SPI, it won't use an address; however, you still
  // need to pass a param. So you can pass zero.
  // For more on this, see: 
  // https://github.com/adafruit/Adafruit_SSD1306/blob/1d52453e3b722e4c7a7bc6b81128138d721b5c27/Adafruit_SSD1306.cpp#L458
  if(!_display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) { // Address 0x3D for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }

  // Pin Setup
  pinMode(PIEZO_PIN, OUTPUT);
  pinMode(VIBRO_PIN, OUTPUT);
}

void loop() {
  if (_gameState == BOOTUP || _gameState == MENU || _gameState == CAUGHT || _gameState == ESCAPED) {
    nonGamePlayLoop();
  } else if (_gameState == FISHING) {
    gamePlayLoop();
  }

  // Contents of the screen buffer (memory) are not render to the display
  // until display is called.
  _display.display();
}

// bell value to make random fish weights
int bellRandom(int minVal, int maxVal, int samples = 3) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += random(minVal, maxVal);
  }
  return sum / samples;
}

void nonGamePlayLoop() {
// Accelerometer tracking variable
  sensors_event_t event;
  accel.getEvent(&event);

  int z = event.acceleration.z;  // Swinging controller remote

  if (_gameState == BOOTUP) {
    showTitleScreen(TITLE);
    _gameState = MENU;
  } else if (_gameState == MENU) {
  } else if (_gameState == CAUGHT) {
    playVictoryTune();
    showResultScreen("tuna caught!", _fishWeight);
  } else if (_gameState == ESCAPED) {
    showResultScreen("It got away!", 0);
  }
  if (z > 15) {  // Controller swung to cast line
    _catchValue = 0;
    _lineTension = 0;
    currentNote = 0;
    noteStart = 0;
    _gameState = FISHING;
  }
}

void gamePlayLoop() {
  unsigned long currMillis = millis();
  
  // Accelerometer tracking variable
  sensors_event_t event;
  accel.getEvent(&event);
  int x = event.acceleration.x;
  int y = event.acceleration.y;

  _display.clearDisplay();

  // Fill background
  _display.fillScreen(WHITE);

  // Prepare pull prompt text
  _display.setTextSize(3);
  _display.setTextColor(BLACK);
  _display.setCursor(20, 20);

  // Random direction swap logic
  if (_fishPullDir == 0) {
    // waiting to start next pull
    if (currMillis >= _fishPullStart) {
      _fishPullDir = random(1, 4);  // 1, 2, or 3
      _fishPullEnd = currMillis + random(2000, 3000);  // active pull period
    }
  } else {
    // active pull, check expiration
    if (currMillis >= _fishPullEnd) {
      _fishPullDir = 0;
      _fishPullStart = currMillis + random(1000, 2000);  // idle period
    }
  }

  // Print prompts
  switch (_fishPullDir) {
    case 0: {
      _display.print("x");
      break;
    }
    case 1: {
      _display.print("^");
      break;
    }
    case 2: {
      _display.print(">");
      break;
    }
    case 3: {
      _display.print("<");
      break;
    }
    default: {
      break;
    }
  }

  // Angle of remote handler
  if (x > 4 && abs(y) < 4) {  // Pulling up
    _rodPullDir = 1;
    drawRod(
      _display.width() / 2 + 17, _display.height(), 
      _display.width() / 2 + 20, 3 * (_display.height() / 4) - 5, 
      _display.width() / 2 + 5, _display.height() / 2 - 5
      );
  } else if (y > 4) {  // Pulling right
    _rodPullDir = 2;
    drawRod(
      _display.width() / 2 + 25, _display.height(), 
      _display.width() / 2 + 30, 3 * (_display.height() / 4),
      _display.width() / 2 + 10, _display.height() / 2
      );
  } else if (y < -4) {  // Pulling left
    _rodPullDir = 3;
    drawRod(
      _display.width() / 2 - 5, _display.height(), 
      _display.width() / 2 - 10, 3 * (_display.height() / 4),
      _display.width() / 2 - 10, _display.height() / 2
      );
  } else {  // Idle fishing rod
    _rodPullDir = 0;
    drawRod(
      _display.width() / 2 + 15, _display.height(),
      _display.width() / 2 + 10, 3 * (_display.height() / 4),
      _display.width() / 2, _display.height() / 2
      );
  }

  // Matching direction handler
  analogWrite(VIBRO_PIN, 0);
  if (_fishPullDir == _rodPullDir && _fishPullDir != 0) {
    if (currMillis >= _correctTime) {
      analogWrite(VIBRO_PIN, 255);
      _catchValue++;
      if (_lineTension > 0) {  // weird workaround for reasonable gameplay
        _lineTension--;
      }
      _correctTime = currMillis + 1000;  // for every second of matching
      _incorrectTime = currMillis + 1000;  // for every second of missing
    }
  } else if (_fishPullDir != _rodPullDir) {
    if (currMillis >= _incorrectTime) {
      _lineTension++;
      _correctTime = currMillis + 1000;  // for every second of matching
      _incorrectTime = currMillis + 1000;  // for every second of missing
    }
  }

  if (_catchValue >= 10) {
    _fishWeight = bellRandom(40, 700);
    _gameState = CAUGHT;
  } else if (_lineTension >= 5) {
    _gameState = ESCAPED;
  }

  _display.display();
}

// Display opening screen
void showTitleScreen(const char* title){
  // Clear the buffer
  _display.clearDisplay();

  // Display title
  _display.setTextSize(2);
  _display.setTextColor(WHITE, BLACK);
  int16_t x1, y1;
  uint16_t textWidth, textHeight;
  _display.getTextBounds(title, 0, 0, &x1, &y1, &textWidth, &textHeight);
  uint16_t xText = _display.width() / 2 - textWidth / 2;
  uint16_t yText = _display.height() / 3 - textHeight / 2;
  _display.setCursor(xText, yText);
  _display.println(title);

  // Display start instruction
  _display.setTextSize(1);
  _display.getTextBounds("Flick to Cast!", 0, 0, &x1, &x1, &textWidth, &textHeight);
  xText = _display.width() / 2 - textWidth / 2;
  yText = 2 * (_display.height() / 3) - textHeight / 2;
  _display.setCursor(xText, yText);
  _display.println(F("Flick to Cast!"));

  _display.display();
}

// Display result screen
void showResultScreen(const char* result, int weight){
  // Clear the buffer
  _display.clearDisplay();

  // Display result
  _display.setTextSize(1);
  _display.setTextColor(WHITE, BLACK);
  int16_t x1, y1;
  uint16_t textWidth, textHeight;
  _display.getTextBounds(result, 0, 0, &x1, &y1, &textWidth, &textHeight);
  uint16_t xText = _display.width() / 2 - textWidth / 2 - 18;
  uint16_t yText = _display.height() / 3 - textHeight / 2;
  _display.setCursor(xText, yText);
  if (weight > 0) {
    _display.print(weight);
    _display.print(" kg ");
  }
  _display.println(result);

  // Display retry instruction
  _display.getTextBounds("Flick to Try Again!", 0, 0, &x1, &x1, &textWidth, &textHeight);
  xText = _display.width() / 2 - textWidth / 2;
  yText = 2 * (_display.height() / 3) - textHeight / 2;
  _display.setCursor(xText, yText);
  _display.println(F("Flick to Try Again!"));

  _display.display();
}

// Adapted from AI given function
void playVictoryTune() {
  unsigned long currMillis = millis();

  if (currentNote >= 4) return;  // tune finished

  if (currentNote == 0 && noteStart == 0) {
    // start tune
    int note = pgm_read_word(&notes[0]);
    int duration = pgm_read_word(&notes[0]);
    tone(PIEZO_PIN, note, duration);
    noteStart = currMillis;
    currentNote = 1;
    return;
  }

  // check if current note finished
  int duration = pgm_read_word(&durations[currentNote - 1]);
  if (currMillis - noteStart >= duration + 30) {
    if (currentNote < 4) {
      int note = pgm_read_word(&notes[currentNote]);
      duration = pgm_read_word(&durations[currentNote]);
      tone(PIEZO_PIN, note, duration);
      noteStart = currMillis;
      currentNote++;
    } else {
      noTone(PIEZO_PIN);
    }
  }
  analogWrite(VIBRO_PIN, 0);
 }

// Adapted from AI given function
// x0,y0 handle; x1,y1 bend point; x2,y2 tip
void drawRod(int x0, int y0, int x1, int y1, int x2, int y2) {
  int steps = 12;

  // segment 1: handle to bend — thicker
  for (int i = 0; i <= steps; i++) {
    float t = (float)i / steps;
    int x = x0 + t * (x1 - x0);
    int y = y0 + t * (y1 - y0);
    int r = (int)(2.0 * (1.0 - t * 0.5)); // 2 down to 1
    if (r > 0) _display.fillCircle(x, y, r, BLACK);
    else _display.drawPixel(x, y, BLACK);
  }

  // segment 2: bend to tip — thinner
  _display.drawLine(x1, y1, x2, y2, BLACK);  // more optimized

  // for (int i = 0; i <= steps; i++) {
  //   float t = (float)i / steps;
  //   int x = x1 + t * (x2 - x1);
  //   int y = y1 + t * (y2 - y1);
  //   int r = (int)(1.0 * (1.0 - t)); // 1 down to 0
  //   if (r > 0) _display.fillCircle(x, y, r, BLACK);
  //   else _display.drawPixel(x, y, BLACK);
  // }
  
  // fishing line: tip to fixed point in water
  _display.drawLine(x2, y2, _display.width() / 2, _display.height() - 5, BLACK);
}
