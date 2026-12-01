#ifndef TRANSITION_H_
    #define TRANSITION_H_
    #include <vector>
    #include <cmath>

struct RGB {
    std::uint8_t r, g, b;
};

class ITransition {
protected:
    float virtual computeBright() const = 0;
    RGB virtual applyBrightness(RGB color) const = 0;
public:
    ITransition() = default;
    ~ITransition() = default;

    RGB virtual computeEffect() = 0;

    void virtual setColors(std::vector<RGB> newColors) = 0;
    void virtual addColor(RGB color) = 0;
    void virtual addColors(std::vector<RGB> newColors) = 0;
    void virtual setMaxBright(float Brightness) noexcept = 0;
    void virtual setMinBright(float Brightness) noexcept = 0;
    void virtual setIncreaseTime(uint64_t ticks) noexcept = 0;
    void virtual setStayTime(uint64_t ticks) noexcept = 0;
    void virtual setDecreaseTime(uint64_t ticks) noexcept = 0;

    std::vector<RGB> virtual getColors() const noexcept = 0;
    float virtual getMaxBright() const noexcept = 0;
    float virtual getMinBright() const noexcept = 0;
    float virtual getBrightness() const noexcept = 0;
    uint64_t virtual getIncreaseTime() const noexcept = 0;
    uint64_t virtual getStayTime() const noexcept = 0;
    uint64_t virtual getDecreaseTime() const noexcept = 0;

    uint8_t virtual getPhase() const noexcept = 0;
    uint64_t virtual getTick() const noexcept = 0;
};

class ATransition : public ITransition {
protected:
    enum Phase {
    INCREASE,
    STAY,
    DECREASE
    };

    Phase phase = STAY;

    float maxBright; // 0 to 1
    float minBright;

    uint64_t tick = 0;
    uint64_t increase_time = 30; // en nombre de tick
    uint64_t stay_time = 30; // ....
    uint64_t decrease_time = 30; // ..

    std::vector<RGB> colors;
    uint8_t colorIndice = 0;

public:
    ATransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, float maxBright = 1, uint8_t minBright = 0) : colors(colors), maxBright(maxBright), minBright(minBright) {
    if (colors.empty())
        colors.push_back(RGB(0, 0, 0));
    };
    ~ATransition() = default;

    float computeBright() const {
    return maxBright;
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

    RGB applyBrightness(RGB color) const {
        float bright = computeBright();
        return RGB(color.r * bright, color.g * bright, color.b * bright);
    };

    void setColors(std::vector<RGB> newColors) {colors = newColors;};
    void addColor(RGB color) {colors.push_back(color);};
    void addColors(std::vector<RGB> newColors) {colors.insert(colors.end(), newColors.begin(), newColors.end());};
    void setMaxBright(float Brightness) noexcept {if (Brightness > 1 || Brightness < 0) return; maxBright = Brightness;};
    void setMinBright(float Brightness) noexcept {if (Brightness > 1 || Brightness < 0) return; minBright = Brightness;};
    void setIncreaseTime(uint64_t ticks) noexcept {increase_time = ticks;};
    void setStayTime(uint64_t ticks) noexcept {stay_time = ticks;};
    void setDecreaseTime(uint64_t ticks) noexcept {decrease_time = ticks;};

    std::vector<RGB> getColors() const noexcept {return colors;};
    float getMaxBright() const noexcept {return maxBright;};
    float getMinBright() const noexcept {return minBright;};
    float getBrightness() const noexcept {return computeBright();};
    uint64_t getIncreaseTime() const noexcept {return increase_time;};
    uint64_t getStayTime() const noexcept {return stay_time;};
    uint64_t getDecreaseTime() const noexcept {return decrease_time;};

    uint8_t getPhase() const noexcept {return (uint8_t)phase;};
    uint64_t getTick() const noexcept {return tick;};
};

class NoneTransition : public ATransition {
public:
    NoneTransition() : ATransition() {};
    NoneTransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 1, uint8_t minBright = 0.1) : ATransition(colors, maxBright, minBright) {};
    ~NoneTransition() = default;
};

class LinearTransition : public ATransition {
public:
    LinearTransition() : ATransition() {};
    LinearTransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 1, uint8_t minBright = 0.1) : ATransition(colors, maxBright, minBright) {};
    ~LinearTransition() = default;

    float computeBright() const override {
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
};

class ExpTransition : public ATransition {
public:
    ExpTransition() : ATransition() {};
    ExpTransition(std::vector<RGB> colors = {RGB(0, 0, 0)}, uint8_t maxBright = 1, uint8_t minBright = 0.1) : ATransition(colors, maxBright, minBright) {};
    ~ExpTransition() = default;

    float computeBright() const override {
        if (phase == STAY)
            return maxBright;
        float Ystart = phase == INCREASE ? minBright : maxBright;
        float Yend    = phase == INCREASE ? maxBright : minBright;
        float Xend    = phase == INCREASE ? increase_time : decrease_time;

        float t = std::min(tick / Xend, 1.0f);
        const float k = 9.0f;
        float f = logf(1.0f + k * t) / logf(1.0f + k);
        return Ystart + (Yend - Ystart) * f;
    }
};

#endif
