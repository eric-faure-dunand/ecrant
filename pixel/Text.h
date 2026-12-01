#ifndef TEXT_H_
    #define TEXT_H_
    #include <string>
    #include <memory>
    #include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
    #include <U8g2_for_Adafruit_GFX.h>

    #include "Transition.h"

U8G2_FOR_ADAFRUIT_GFX u8g2;
MatrixPanel_I2S_DMA *display = nullptr;

#define PANEL_WIDTH  64   // largeur en LED (mettre 32 si ton panneau fait 32x32)
#define PANEL_HEIGHT 32   // hauteur en LED
#define PANEL_CHAIN  1    // nombre de panneaux chaines

auto SetColor(RGB color) {
    return display->color565(color.r, color.g, color.b);
}

class Text {
    std::string txt;
    int32_t x,y;
    bool scroll;
    Transition tr;
    const uint8_t* font;
    bool scrollRight;

public:
    Text(std::string txt = "", int16_t x = 0, int16_t y = 0, bool scroll = false, Transition transi = Transition(), const uint8_t* u8g2Font = u8g2_font_helvR08_tf, bool scrollRight = 0) : txt(txt), x(x), y(y), scroll(scroll), tr(transi), font(u8g2Font), scrollRight(scrollRight) {};
    ~Text() = default;

    Text& operator= (Text& other) {
        txt = other.txt;
        x = other.x;
        y = other.y;
        scroll = other.scroll;
        tr = other.tr;
        font = other.font;
        scrollRight = other.scrollRight;
        return *this;
    };

    void print() {
        u8g2.setFont(font);
        u8g2.setCursor(x, y);
        u8g2.setForegroundColor(SetColor(tr.computeEffect()));
        u8g2.print(txt.data());

        if (!scroll)
            return;
        x += scrollRight ? 1 : -1;
        if (x < -u8g2.getUTF8Width(txt.data()) && !scrollRight)
            x = PANEL_WIDTH;
        if (x > PANEL_WIDTH && scrollRight)
            x = -u8g2.getUTF8Width(txt.data());
    };

    Text& setText(std::string text) {txt = text; return *this;};
    Text& setPosition(int32_t newX, int32_t newY) {x = newX; y = newY; return *this;};
    Text& setScroll(bool doScroll) {scroll = doScroll; return *this;};
    Text& setTransi(Transition transi) {tr = transi; return *this;};
    Text& setFont(const uint8_t* u8g2Font) {font = u8g2Font; return *this;};

    char *getText() const noexcept {return (char *)txt.data();};
    int32_t getx() const noexcept {return x;};
    int32_t gety() const noexcept {return y;};
    bool getScroll() const noexcept {return scroll;};
};

#endif