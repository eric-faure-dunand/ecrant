// Test d'un panneau LED RGB HUB75 avec un ESP32 classique (ESP32-WROOM-32)
//
// Bibliotheques a installer (Croquis > Inclure une bibliotheque > Gerer les bibliotheques) :
//   - "ESP32 HUB75 LED MATRIX PANEL DMA Display"
//   - "Adafruit GFX Library"
//   - "U8g2_for_Adafruit_GFX"
//
// Cablage (brochage par defaut de la bibliotheque) :
//   R1 -> D25   G1 -> D26   B1 -> D27
//   R2 -> D14   G2 -> D12   B2 -> D13
//   A  -> D23   B  -> D19   C  -> D5    D -> TX2 (= GPIO17)
//   CLK -> RX2 (= GPIO16)   STB (LAT) -> D4   OE -> D15   GND -> GND

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <vector>
#include <memory>
#include <cmath>

U8G2_FOR_ADAFRUIT_GFX u8g2;

#define PANEL_WIDTH  64   // largeur en LED (mettre 32 si ton panneau fait 32x32)
#define PANEL_HEIGHT 32   // hauteur en LED
#define PANEL_CHAIN  1    // nombre de panneaux chaines
const unsigned long FRAME_MS = 1000 / 60;   // ≈ 60 images/s
unsigned long derniereFrame = 0;

#define COLOR_PRINCIPAL RGB(1,58,251)

MatrixPanel_I2S_DMA *display = nullptr;

struct RGB {
  std::uint8_t r, g, b;
};

auto SetColor(RGB color) {
  return display->color565(color.r, color.g, color.b);
}

class ITransition {
public:
  ITransition() = default;
  ~ITransition() = default;

  RGB virtual computeEffect();

  void virtual setColors(std::vector<RGB> newColors) = 0;
  void virtual addColor(RGB color) = 0;
  void virtual addColors(std::vector<RGB> newColors);
  void virtual setMaxBright(uint8_t Brightness) noexcept = 0;
  void virtual setMinBright(uint8_t Brightness) noexcept = 0;
  void setIncreaseTime(uint64_t ticks) noexcept = 0;
  void setStayTime(uint64_t ticks) noexcept = 0;
  void setDecreaseTime(uint64_t ticks) noexcept = 0;

  std::vector<RGB> virtual getColors() const noexcept = 0;
  uint8_t virtual getMaxBright() const noexcept = 0;
  uint8_t virtual getMinBright() const noexcept = 0;
  uint8_t virtual getBrightness() const noexcept = 0;
  uint64_t getIncreaseTime() const noexcept = 0;
  uint64_t getStayTime() const noexcept = 0;
  uint64_t getDecreaseTime() const noexcept = 0;
};

class ATransition : public ITransition {
protected:
  enum Phase {
    INCREASE,
    STAY,
    DECREASE
  };

  Phase phase = STAY;

  uint8_t maxBright;
  uint8_t minBright;
  uint8_t brightStep = 0;

  uint64_t tick = 0;
  uint64_t increase_time = 60; // en 60éme de secondes
  uint64_t stay_time = 60 * 2; // en 60éme de secondes
  uint64_t decrease_time = 60; // en 60éme de secondes

  std::vector<RGB> colors;
  uint8_t colorIndice = 0;

  uint8_t computeBrightStep() {
    brightStep = (maxBright - minBright) / (phase == INCREASE ? increase_time : decrease_time);
  }

public:
  ATransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 60, uint8_t minBright = 0) : colors(colors), maxBright(maxBright), minBright(minBright) {
    if (colors.empty())
      colors.push_back(RGB(0, 0, 0));
    computeBrightStep();
  };
  ~ATransition() = default;

  RGB computeEffect() {
    uint64_t tick_max = (phase == INCREASE ? increase_time : (phase == DECREASE ? decrease_time : stay_time));

    if (tick > tick_max) {
      if (phase == DECREASE) {
        colorIndice = (colorIndice + 1) % colors.size();
        phase = INCREASE;
      } else
        phase = static_cast<Phase>(phase + 1);
      tick = 0;
    }
    tick++;
    return colors[colorIndice];
  };

  uint8_t computeBright() {
    return 60;
  };

  void setColors(std::vector<RGB> newColors) {colors = newColors;};
  void addColor(RGB color) {colors.push_back(color);};
  void addColors(std::vector<RGB> newColors) {colors.insert(colors.end(), newColors.begin(), newColors.end());};
  void setMaxBright(uint8_t Brightness) noexcept {maxBright = Brightness; computeBrightStep();};
  void setMinBright(uint8_t Brightness) noexcept {minBright = Brightness; computeBrightStep();};
  void setIncreaseTime(uint64_t ticks) noexcept {increase_time = ticks;};
  void setStayTime(uint64_t ticks) noexcept {stay_time = ticks;};
  void setDecreaseTime(uint64_t ticks) noexcept {decrease_time = ticks;};

  std::vector<RGB> getColors() const noexcept {return colors;};
  uint8_t getMaxBright() const noexcept {return maxBright;};
  uint8_t getMinBright() const noexcept {return minBright;};
  uint8_t getBrightness() const noexcept {return computeBright;};
  uint64_t getIncreaseTime() const noexcept {return increase_time;};
  uint64_t getStayTime() const noexcept {return stay_time;};
  uint64_t getDecreaseTime() const noexcept {return decrease_time;};
};

class NoneTransition : public ATransition {
public:
  NoneTransition() : ATransition() {};
  NoneTransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 60, uint8_t minBright = 2) : ATransition(colors, maxBright, minBright) {};
  ~NoneTransition();
};

class LinearTransition : public ATransition {
public:
  LinearTransition() : ATransition() {};
  LinearTransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 60, uint8_t minBright = 2) : ATransition(colors, maxBright, minBright) {};
  ~LinearTransition();

  uint8_t computeBright() override {
    if (phase == STAY)
      return maxBright;
    uint8_t Ystart = phase == INCREASE ? minBright : maxBright;
    uint8_t Yend = phase == INCREASE ? maxBright : minBright;
    uint8_t Xend = phase == INCREASE ? increase_time : decrease_time;

    return Ystart + tick * ((Ystart - Yend) / Xend);
  };
};

class ExpTransition : public ATransition {
public:
  ExpTransition() : ATransition() {};
  ExpTransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 60, uint8_t minBright = 2) : ATransition(colors, maxBright, minBright) {};
  ~ExpTransition();

  uint8_t computeBright() override {
    if (phase == STAY)
      return maxBright;
    uint8_t Ystart = phase == INCREASE ? minBright : maxBright;
    uint8_t Yend = phase == INCREASE ? maxBright : minBright;
    uint8_t Xend = phase == INCREASE ? increase_time : decrease_time;
    float Dfact = Yend - Ystart;

    if (tick == 0)
      return Ystart;
    if (tick == Xend)
      return Yend;
    return uint8_t(log((float)(Xend - X) / (float)Dfact) * (float)(- Dfact)) + Ystart;
  };
};

ITransition *effect = nullptr;

void setup() {
  HUB75_I2S_CFG mxconfig(PANEL_WIDTH, PANEL_HEIGHT, PANEL_CHAIN);

  display = new MatrixPanel_I2S_DMA(mxconfig);
  display->begin();
  display->setBrightness8(60);
  display->clearScreen();

  u8g2.begin(*display);

  effect = new LinearTransition({RGB(0, 255, 151), RGB(255, 95, 58), RGB(255, 30, 247)});
}

void loop() {

  if (millis() - derniereFrame < FRAME_MS) return;
  derniereFrame = millis();
  display->clearScreen();

  showPrincipalText("{Epitech}", 0, 14);
  showSecondaryText("Hub_", 30, 29);

}

void showPrincipalText(char *txt, int x, int y) {
  u8g2.setFont(u8g2_font_helvB10_tf);
  u8g2.setForegroundColor(SetColor(COLOR_PRINCIPAL));
  u8g2.setCursor(x, y);
  u8g2.print(txt);
}

void showSecondaryText(char *txt, int x, int y) {

  u8g2.setFont(u8g2_font_helvR08_tf);
  u8g2.setCursor(x, y);

  u8g2.setForegroundColor(SetColor(effect->computeEffect()));
  display->setBrightness8(effect->getBrightness());

  u8g2.print(txt);
}