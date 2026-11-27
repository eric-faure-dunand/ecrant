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

U8G2_FOR_ADAFRUIT_GFX u8g2;

#define PANEL_WIDTH  64   // largeur en LED (mettre 32 si ton panneau fait 32x32)
#define PANEL_HEIGHT 32   // hauteur en LED
#define PANEL_CHAIN  1    // nombre de panneaux chaines
const unsigned long FRAME_MS = 16;   // ≈ 60 images/s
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
  ITransition() {} = default;
  ~ITransition() {} = default;

  void setColors(std::vector<RGB> newColors) virtual;
  void setEffect(Transition effect) virtual;
  void addColor(RGB color) virtual;
  void addColors(std::vector<RGB> newColors) virtual;
  void setMaxBright(uint8_t Brightness) virtual noexcept;
  void setMinBright(uint8_t Brightness) virtual noexcept;
  void setBrightStep(uint8_t step) virtual noexcept;

  std::vector<RGB> getColors() const virtual noexcept;
  Transition getEffect() const virtual noexcept;
  uint8_t getMaxBright() const virtual noexcept;
  uint8_t getMinBright() const virtual noexcept;
  uint8_t getBrightStep() const virtual noexcept;
  uint8_t getBrightness() const virtual noexcept;
};

class ATransition : public ITransition {
  uint8_t maxBright;
  uint8_t minBright;
  uint8_t brightStep;

  Transition curentEffect;

  enum Phase {
    INCREASE,
    STAY,
    DECREASE
  };

  Phase phase = STAY;
  uint8_t brightness = 60;

  uint64_t tick = 0;
  uint54_t increase_time = 

  std::vector<RGB> colors;
  uint8_t colorIndice = 0;
public:
  ATransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, Transition curentEffect = None, uint8_t maxBright = 60, uint8_t minBright = 2, uint8_t brightStep = 2) : colors(colors), maxBright(maxBright), minBright(minBright), brightStep(brightStep) {};
  ~ATransition() = default;

  void setColors(std::vector<RGB> newColors) {colors = newColors;};
  void setEffect(Transition effect) {curentEffect = effect;};
  void addColor(RGB color) {colors.push_back(color);};
  void addColors(std::vector<RGB> newColors) {colors.insert(colors.end(), newColors.begin(), newColors.end());};
  void setMaxBright(uint8_t Brightness) noexcept {maxBright = Brightness;};
  void setMinBright(uint8_t Brightness) noexcept {minBright = Brightness;};
  void setBrightStep(uint8_t step) noexcept {brightStep = step;};

  std::vector<RGB> getColors() const noexcept {return colors;};
  Transition getEffect() const noexcept {return curentEffect;};
  uint8_t getMaxBright() const noexcept {return maxBright;};
  uint8_t getMinBright() const noexcept {return minBright;};
  uint8_t getBrightStep() const noexcept {return brightStep;};
  uint8_t getBrightness() const noexcept {return brightness;};
};

class EffectManager {
public:
  enum Transition {
    None,
    Fade
  };

private :
  uint8_t maxBright;
  uint8_t minBright;
  uint8_t brightStep;

  Transition curentEffect;

  enum Phase {
    INCREASE,
    STAY,
    DECREASE
  };

  Phase phase = STAY;
  uint8_t brightness = 60;
  uint64_t tick = 0;

  std::vector<RGB> colors;
  uint8_t colorIndice = 0;

public:

  EffectManager(std::vector<RGB> colors = {RGB(0, 0, 0)}, Transition curentEffect = None, uint8_t maxBright = 60, uint8_t minBright = 2, uint8_t brightStep = 2) : colors(colors), maxBright(maxBright), minBright(minBright), brightStep(brightStep) {};
  ~EffectManager() = default;

  RGBA computeFade() {
    if (tick )
    tick++;
    return colors[colorIndice];
  }

  RGB computeColor() {
    switch curentEffect {
      case Fade : return computeFade(); break;
      case default: return colors[colorIndice]; break;
    }
  }

  void setColors(std::vector<RGB> newColors) {colors = newColors;};
  void setEffect(Transition effect) {curentEffect = effect;};
  void addColor(RGB color) {colors.push_back(color);};
  void addColors(std::vector<RGB> newColors) {colors.insert(colors.end(), newColors.begin(), newColors.end());};
  void setMaxBright(uint8_t Brightness) noexcept {maxBright = Brightness;};
  void setMinBright(uint8_t Brightness) noexcept {minBright = Brightness;};
  void setBrightStep(uint8_t step) noexcept {brightStep = step;};

  std::vector<RGB> getColors() const noexcept {return colors;};
  Transition getEffect() const noexcept {return curentEffect;};
  uint8_t getMaxBright() const noexcept {return maxBright;};
  uint8_t getMinBright() const noexcept {return minBright;};
  uint8_t getBrightStep() const noexcept {return brightStep;};
  uint8_t getBrightness() const noexcept {return brightness;};
};

EffectManager *effect = nullptr;

void setup() {
  HUB75_I2S_CFG mxconfig(PANEL_WIDTH, PANEL_HEIGHT, PANEL_CHAIN);

  display = new MatrixPanel_I2S_DMA(mxconfig);
  display->begin();
  display->setBrightness8(60);
  display->clearScreen();

  u8g2.begin(*display);

  effect = new EffectManager({RGB(0, 255, 151), RGB(255, 95, 58), RGB(255, 30, 247)});
}

void loop() {
  //display->clearScreen();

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

  u8g2.setForegroundColor(SetColor(effect->getColors()[0]));
  display->setBrightness8(60);

  u8g2.print(txt);
}