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
 * @brief Centralized minimalist white (#FFFFFF), petrol (#032430), & warm sand (#EFEAE3) UI theme.
 */
struct UITheme {
    // Primary white & warm sand (#EFEAE3) surfaces
    static inline const sf::Color kBackground{255, 255, 255};     // #FFFFFF
    static inline const sf::Color kHeaderBg{239, 234, 227};       // #EFEAE3
    static inline const sf::Color kPanelBg{255, 255, 255};        // #FFFFFF
    static inline const sf::Color kPanelHeaderBg{239, 234, 227};  // #EFEAE3
    static inline const sf::Color kPanelBorder{223, 217, 207};    // #DFD9CF
    static inline const sf::Color kGridLine{236, 232, 225};       // #ECE8E1

    // Secondary accents strictly anchored on #032430 and its shades
    static inline const sf::Color kSecondaryCopper{14, 82, 107};  // #0E526B
    static inline const sf::Color kSecondaryFlame{3, 36, 48};     // #032430
    static inline const sf::Color kCopperSoft{3, 36, 48};         // #032430
    static inline const sf::Color kMeasuredGold{14, 82, 107};     // #0E526B

    // Semantic aliases mapped cleanly to the white, #032430 & #EFEAE3 palette
    static inline const sf::Color kAccentCyan{3, 36, 48};          // #032430
    static inline const sf::Color kAccentCyanHover{7, 58, 77};     // #073A4D
    static inline const sf::Color kAccentBlue{148, 171, 181};      // #94ABB5 (non-target bars)
    static inline const sf::Color kTargetGreen{3, 36, 48};         // #032430 (target bars)
    static inline const sf::Color kTargetGreenBright{14, 82, 107}; // #0E526B (target highlights)
    static inline const sf::Color kWarningAmber{14, 82, 107};      // #0E526B (secondary highlight)
    static inline const sf::Color kDangerRed{185, 28, 28};         // #B91C1C (validation error)

    // Minimalist light button & input surfaces
    static inline const sf::Color kButtonBg{247, 245, 241};        // #F7F5F1
    static inline const sf::Color kButtonHover{239, 234, 227};     // #EFEAE3
    static inline const sf::Color kButtonPressed{223, 217, 207};   // #DFD9CF
    static inline const sf::Color kButtonDisabled{250, 249, 247};  // #FAF9F7

    static inline const sf::Color kInputBg{255, 255, 255};         // #FFFFFF
    static inline const sf::Color kInputFocusBorder{3, 36, 48};    // #032430

    // High-contrast petrol ink typography
    static inline const sf::Color kTextPrimary{3, 36, 48};         // #032430
    static inline const sf::Color kTextSecondary{58, 85, 96};      // #3A5560
    static inline const sf::Color kTextMuted{108, 130, 139};       // #6C828B
    static inline const sf::Color kTextOnAccent{255, 255, 255};    // #FFFFFF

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
