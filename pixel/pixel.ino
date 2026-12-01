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

#include <WiFi.h>
#include <WebServer.h>
#include "Text.h"

WebServer server(80);
String texte = "{Epitech}";

const unsigned long FRAME_MS = 1000 / 15;   // ≈ 30 images/s
unsigned long derniereFrame = 0;

#define COLOR_PRINCIPAL RGB(1,58,251)


Text toptxt;
Text botomtxt;

void setup() {
  HUB75_I2S_CFG mxconfig(PANEL_WIDTH, PANEL_HEIGHT, PANEL_CHAIN);

  display = new MatrixPanel_I2S_DMA(mxconfig);
  display->begin();
  display->setBrightness8(60);
  display->clearScreen();

  u8g2.begin(*display);

  Transition tr = Transition({RGB(0, 255, 151), RGB(255, 95, 58), RGB(255, 30, 247)});
  Transition Nonetr;

  Nonetr.setColors((std::vector<RGB>){COLOR_PRINCIPAL});

  toptxt.setFont(u8g2_font_helvB10_tf).setPosition(0, 14).setText(texte.c_str()).setTransi(Nonetr).setScroll(1);
  botomtxt.setFont(u8g2_font_helvR08_tf).setTransi(tr.setEffect(LINEAR)).setPosition(32, 29).setText("HUB_");

  WiFi.softAP("PanneauLED", "EpitechNice");

  server.on("/", []() {
    if (server.hasArg("t")) texte = server.arg("t");
    server.send(200, "text/html; charset=utf-8",
      "<form><input name='t' value='" + texte + "'><button>Afficher</button></form>");
  });
  server.begin();
}

void loop() {
  server.handleClient();

  if (millis() - derniereFrame < FRAME_MS) return;
  toptxt.setText(texte.c_str());
  derniereFrame = millis();
  display->clearScreen();

  toptxt.print();
  botomtxt.print();
}

