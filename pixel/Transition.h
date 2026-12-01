#ifndef TRANSITION_H_
    #define TRANSITION_H_
    #include <vector>
    #include <cmath>

struct RGB {
    std::uint8_t r, g, b;
};

enum Effect {
    None,
    LINEAR,
    EXP
};

class Transition {
protected:
    enum Phase {
        INCREASE,
        STAY,
        DECREASE
    };

    Effect eff = None;

    Phase phase = STAY;

    float maxBright; // 0 to 1
    float minBright;

    uint64_t tick = 0;
    uint64_t increase_time = 15; // en nombre de tick
    uint64_t stay_time = 15; // ....
    uint64_t decrease_time = 15; // ..

    std::vector<RGB> colors;
    uint8_t colorIndice = 0;

public:
    Transition(std::vector<RGB> colors = {RGB(0, 0, 0)}, float maxBright = 1, uint8_t minBright = 0) : colors(colors), maxBright(maxBright), minBright(minBright) {
    if (colors.empty())
        colors.push_back(RGB(0, 0, 0));
    };
    ~Transition() = default;

    Transition& operator=(Transition &other){
        eff = other.eff;
        phase = other.phase;
        maxBright = other.maxBright;
        minBright = other.minBright;
        tick = other.tick;
        increase_time = other.increase_time;
        stay_time = other.stay_time;
        decrease_time = other.decrease_time;
        colors = other.colors;
        colorIndice = other.colorIndice;
        return *this;
    };

    RGB computeEffect() {
        uint64_t tick_max = (phase == INCREASE ? increase_time : (phase == DECREASE ? decrease_time : stay_time));

        if (tick > tick_max) {
            if (phase == DECREASE) {
                colorIndice = (colorIndice + 1) % colors.size();
                phase = INCREASE;
            } else
                phase = phase == INCREASE ? STAY : DECREASE;
            tick = 0;
        }
        RGB res = applyBrightness(colors[colorIndice]);
        tick++;
        return res;
    };

    float computeBright() const {
        switch (eff) {
            case LINEAR : return computeBrightLinear();
            case EXP : return computeBrightExp();
            default : return computeBrightNone();
        }
    };

    RGB applyBrightness(RGB color) const {
        float bright = computeBright();
        return RGB(color.r * bright, color.g * bright, color.b * bright);
    };

    Transition& setColors(std::vector<RGB> newColors) {colors = newColors; return *this;};
    Transition& addColor(RGB color) {colors.push_back(color); return *this;};
    Transition& addColors(std::vector<RGB> newColors) {colors.insert(colors.end(), newColors.begin(), newColors.end()); return *this;};
    Transition& setMaxBright(float Brightness) noexcept {if (Brightness > 1 || Brightness < 0) return *this; maxBright = Brightness; return *this;};
    Transition& setMinBright(float Brightness) noexcept {if (Brightness > 1 || Brightness < 0) return *this; minBright = Brightness; return *this;};
    Transition& setIncreaseTime(uint64_t ticks) noexcept {increase_time = ticks; return *this;};
    Transition& setStayTime(uint64_t ticks) noexcept {stay_time = ticks; return *this;};
    Transition& setDecreaseTime(uint64_t ticks) noexcept {decrease_time = ticks; return *this;};
    Transition& setEffect(Effect effct) {eff = effct; return *this;};

    std::vector<RGB> getColors() const noexcept {return colors;};
    float getMaxBright() const noexcept {return maxBright;};
    float getMinBright() const noexcept {return minBright;};
    float getBrightness() const noexcept {return computeBright();};
    uint64_t getIncreaseTime() const noexcept {return increase_time;};
    uint64_t getStayTime() const noexcept {return stay_time;};
    uint64_t getDecreaseTime() const noexcept {return decrease_time;};

    uint8_t getPhase() const noexcept {return (uint8_t)phase;};
    uint64_t getTick() const noexcept {return tick;};

    float computeBrightNone() const {
        return maxBright;
    };

    float computeBrightLinear() const {
        if (phase == STAY)
            return maxBright;
        float Ystart = phase == INCREASE ? minBright : maxBright;
        float Yend = phase == INCREASE ? maxBright : minBright;
        float Xend = phase == INCREASE ? increase_time : decrease_time;

        float t = tick / Xend;
        if (t > 1)
            t = 1;
        return Ystart + (Yend - Ystart) * t;
    };

    float computeBrightExp() const {
        if (phase == STAY)
            return maxBright;
        float Ystart = phase == INCREASE ? minBright : maxBright;
        float Yend    = phase == INCREASE ? maxBright : minBright;
        float Xend    = phase == INCREASE ? increase_time : decrease_time;

        float t = std::min(tick / Xend, 1.0f);
        const float k = 9.0f;
        float f = logf(1.0f + k * t) / logf(1.0f + k);
        return Ystart + (Yend - Ystart) * f;
    };
};

#endif