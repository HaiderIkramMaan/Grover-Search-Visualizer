#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstdint>
#include <string>

namespace gsv {

/**
 * @brief Centralized minimalist dark forest (#072B1C) & copper (#AA5B28 / #DA6119) UI theme.
 */
struct UITheme {
    // Primary surfaces derived from #072B1C
    static inline const sf::Color kBackground{7, 43, 28};       // #072B1C
    static inline const sf::Color kHeaderBg{5, 33, 21};         // #052115
    static inline const sf::Color kPanelBg{11, 53, 36};         // #0B3524
    static inline const sf::Color kPanelHeaderBg{14, 62, 42};   // #0E3E2A
    static inline const sf::Color kPanelBorder{25, 77, 56};     // #194D38
    static inline const sf::Color kGridLine{18, 63, 45};        // #123F2D

    // Secondary accents strictly anchored on #AA5B28 and #DA6119
    static inline const sf::Color kSecondaryCopper{170, 91, 40};  // #AA5B28
    static inline const sf::Color kSecondaryFlame{218, 97, 25};   // #DA6119
    static inline const sf::Color kCopperSoft{242, 132, 68};      // #F28444
    static inline const sf::Color kMeasuredGold{244, 192, 149};   // #F4C095

    // Semantic aliases mapped cleanly to the forest & copper palette
    static inline const sf::Color kAccentCyan{218, 97, 25};        // #DA6119
    static inline const sf::Color kAccentCyanHover{234, 121, 53};  // #EA7935
    static inline const sf::Color kAccentBlue{42, 107, 81};        // #2A6B51 (non-target bars)
    static inline const sf::Color kTargetGreen{218, 97, 25};       // #DA6119 (target bars)
    static inline const sf::Color kTargetGreenBright{242, 132, 68};// #F28444 (target highlights)
    static inline const sf::Color kWarningAmber{170, 91, 40};      // #AA5B28 (secondary highlight)
    static inline const sf::Color kDangerRed{224, 82, 70};         // #E05246 (validation error)

    // Minimalist button & input surfaces
    static inline const sf::Color kButtonBg{15, 66, 46};           // #0F422E
    static inline const sf::Color kButtonHover{22, 82, 58};        // #16523A
    static inline const sf::Color kButtonPressed{9, 46, 31};       // #092E1F
    static inline const sf::Color kButtonDisabled{10, 47, 32};     // #0A2F20

    static inline const sf::Color kInputBg{6, 36, 23};             // #062417
    static inline const sf::Color kInputFocusBorder{218, 97, 25};  // #DA6119

    // Warm ivory & muted sage typography
    static inline const sf::Color kTextPrimary{244, 241, 234};     // #F4F1EA
    static inline const sf::Color kTextSecondary{169, 190, 181};   // #A9BEB5
    static inline const sf::Color kTextMuted{111, 140, 127};       // #6F8C7F

    static constexpr float kOuterMargin = 18.0F;
    static constexpr float kPanelGap = 14.0F;
    static constexpr float kPanelPadding = 14.0F;
    static constexpr float kPanelHeaderHeight = 32.0F;
};

enum class ButtonStyle {
    Primary,
    Secondary,
    Success,
    Warning,
    Accent
};

/**
 * @brief Reusable interactive mouse button with hover, press, and active states.
 */
class UIButton {
public:
    UIButton() = default;
    UIButton(
        std::string label,
        ButtonStyle style = ButtonStyle::Secondary,
        unsigned int fontSize = 13U
    );

    void setBounds(const sf::FloatRect& bounds);
    sf::FloatRect getBounds() const noexcept;

    void setLabel(const std::string& label);
    const std::string& getLabel() const noexcept;

    void setStyle(ButtonStyle style) noexcept;
    void setEnabled(bool enabled) noexcept;
    bool isEnabled() const noexcept;

    void setActive(bool active) noexcept;
    bool isActive() const noexcept;

    bool contains(sf::Vector2f point) const noexcept;
    void handleMouseMove(sf::Vector2f point) noexcept;
    bool handleMousePress(sf::Vector2f point) noexcept;
    bool handleMouseRelease(sf::Vector2f point) noexcept;

    void draw(sf::RenderTarget& target, const sf::Font* font) const;

private:
    sf::Color resolveFillColor() const noexcept;
    sf::Color resolveBorderColor() const noexcept;

    std::string label_;
    ButtonStyle style_{ButtonStyle::Secondary};
    unsigned int fontSize_{13U};
    sf::FloatRect bounds_{{0.0F, 0.0F}, {0.0F, 0.0F}};
    bool hovered_{false};
    bool pressed_{false};
    bool enabled_{true};
    bool active_{false};
    mutable sf::RectangleShape shape_;
};

/**
 * @brief Reusable titled panel surface with subtle border and header bar.
 */
class UIPanel {
public:
    UIPanel() = default;
    explicit UIPanel(std::string title);

    void setTitle(const std::string& title);
    void setBounds(const sf::FloatRect& bounds);
    sf::FloatRect getBounds() const noexcept;
    sf::FloatRect getContentBounds() const noexcept;

    void draw(sf::RenderTarget& target, const sf::Font* font) const;

private:
    std::string title_;
    sf::FloatRect bounds_{{0.0F, 0.0F}, {0.0F, 0.0F}};
    mutable sf::RectangleShape bodyShape_;
    mutable sf::RectangleShape headerShape_;
};

/**
 * @brief Reusable single-line interactive text input box for target index entry.
 */
class UITextField {
public:
    UITextField() = default;
    explicit UITextField(std::string initialText, std::size_t maxLength = 48U);

    void setBounds(const sf::FloatRect& bounds);
    sf::FloatRect getBounds() const noexcept;

    void setText(const std::string& text);
    const std::string& getText() const noexcept;

    void setFocused(bool focused) noexcept;
    bool isFocused() const noexcept;

    void setInvalid(bool invalid) noexcept;

    bool handleClick(sf::Vector2f point) noexcept;
    bool handleTextEntered(std::uint32_t unicode);
    void handleBackspace();

    void draw(sf::RenderTarget& target, const sf::Font* font) const;

private:
    std::string text_;
    std::size_t maxLength_{48U};
    sf::FloatRect bounds_{{0.0F, 0.0F}, {0.0F, 0.0F}};
    bool focused_{false};
    bool invalid_{false};
    mutable sf::RectangleShape boxShape_;
};

/**
 * @brief Reusable UI font-loading, text-rendering, and numeric formatting helpers.
 */
class UIComponents {
public:
    UIComponents() = default;
    ~UIComponents() = default;

    /**
     * @brief Discovers and loads a font from assets/fonts first, then portable OS fallbacks.
     *
     * Never crashes if no font is available; returns false cleanly so callers can
     * still render shapes without throwing.
     */
    static bool loadBestAvailableFont(sf::Font& outFont, std::string& outLoadedPath);

    static void drawText(
        sf::RenderTarget& target,
        const sf::Font* font,
        const std::string& content,
        sf::Vector2f position,
        unsigned int characterSize,
        sf::Color color = UITheme::kTextPrimary,
        bool bold = false
    );

    static void drawCenteredText(
        sf::RenderTarget& target,
        const sf::Font* font,
        const std::string& content,
        sf::Vector2f center,
        unsigned int characterSize,
        sf::Color color = UITheme::kTextPrimary,
        bool bold = false
    );

    static void drawRightAlignedText(
        sf::RenderTarget& target,
        const sf::Font* font,
        const std::string& content,
        sf::Vector2f rightTop,
        unsigned int characterSize,
        sf::Color color = UITheme::kTextPrimary,
        bool bold = false
    );

    static std::string formatFixed(double value, int decimals = 4);
    static std::string formatPercent(double probability, int decimals = 2);
};

} // namespace gsv
