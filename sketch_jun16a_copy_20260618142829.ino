#include <BluetoothSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define WIDTH 128
#define HEIGHT 64

BluetoothSerial BT;
Adafruit_SSD1306 display(WIDTH, HEIGHT, &Wire, -1);

// Player
int px = 60, py = 50;
int hp = 5;
int score = 0;
bool dead = false;

// Bullet
bool bullet = false;
int bx, by;

// Enemies
#define ENEMY_COUNT 5
int ex[ENEMY_COUNT];
int ey[ENEMY_COUNT];

// Explosion
int boomX, boomY;
int boomSize = 0;


// Reset Game
void resetGame()
{
  px = 60;
  py = 50;
  hp = 5;
  score = 0;
  dead = false;
  bullet = false;

  for(int i=0;i<ENEMY_COUNT;i++)
  {
    ex[i] = random(5,120);
    ey[i] = random(-60,0);
  }
}


void setup()
{
  Serial.begin(115200);

  BT.begin("PUBG_ESP32");

  display.begin(SSD1306_SWITCHCAPVCC,0x3C);
  display.clearDisplay();

  randomSeed(analogRead(34));

  resetGame();
}


// Bluetooth Controls
void controls()
{
  if(BT.available())
  {
    char cmd = BT.read();

    if(cmd=='F') py -= 4;
    if(cmd=='B') py += 4;
    if(cmd=='L') px -= 4;
    if(cmd=='R') px += 4;

    if(cmd=='X' && !bullet)
    {
      bx = px + 3;
      by = py;
      bullet = true;
    }

    if(cmd=='Y')
      resetGame();
  }

  px = constrain(px, 3, 118);
  py = constrain(py, 15, 58);
}


// Bullet movement
void updateBullet()
{
  if(bullet)
  {
    by -= 6;

    if(by < 0)
      bullet = false;
  }
}


// Enemy AI
void enemyAI()
{
  for(int i=0;i<ENEMY_COUNT;i++)
  {
    // Follow player
    if(ex[i] < px)
      ex[i]++;

    if(ex[i] > px)
      ex[i]--;

    ey[i] += 1;


    // Hit player
    if(abs(px-ex[i]) < 6 &&
       abs(py-ey[i]) < 6)
    {
      hp--;

      ex[i] = random(0,120);
      ey[i] = -20;

      if(hp <= 0)
        dead = true;
    }


    // Bullet hit enemy
    if(bullet &&
       abs(bx-ex[i]) < 5 &&
       abs(by-ey[i]) < 5)
    {
      score++;

      boomX = ex[i];
      boomY = ey[i];
      boomSize = 8;

      bullet = false;

      ex[i] = random(0,120);
      ey[i] = -30;
    }


    // Enemy goes out of screen
    if(ey[i] > 64)
    {
      ex[i] = random(0,120);
      ey[i] = -20;
    }
  }
}


// Draw game
void drawGame()
{
  display.clearDisplay();

  // Score and Health
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0,0);
  display.print("HP:");
  display.print(hp);

  display.setCursor(65,0);
  display.print("K:");
  display.print(score);


  // Battlefield
  display.drawRect(0,10,128,54,SSD1306_WHITE);


  // Player
  display.fillRect(px, py, 7, 7, SSD1306_WHITE);
  display.drawLine(px+7, py+3, px+12, py+3, SSD1306_WHITE);


  // Bullet
  if(bullet)
    display.fillCircle(bx, by, 1, SSD1306_WHITE);


  // Enemies
  for(int i=0;i<ENEMY_COUNT;i++)
  {
    display.drawCircle(ex[i], ey[i], 3, SSD1306_WHITE);
  }


  // Explosion
  if(boomSize > 0)
  {
    display.drawCircle(boomX, boomY, boomSize, SSD1306_WHITE);
    boomSize--;
  }


  display.display();
}


// Game Over Screen
void gameOverScreen()
{
  display.clearDisplay();

  display.setTextSize(2);
  display.setCursor(20,15);
  display.println("DEAD");

  display.setTextSize(1);
  display.setCursor(10,45);
  display.print("Press Y Restart");

  display.display();
}


// Main Loop
void loop()
{
  if(dead)
  {
    gameOverScreen();

    if(BT.available())
    {
      char cmd = BT.read();

      if(cmd == 'Y')
        resetGame();
    }

    delay(50);
    return;
  }


  controls();
  updateBullet();
  enemyAI();
  drawGame();

  delay(35);
}