#include "visualization/UIComponents.h"

#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <utility>

namespace gsv {

// -----------------------------------------------------------------------------
// UIButton
// -----------------------------------------------------------------------------
UIButton::UIButton(std::string label, ButtonStyle style, unsigned int fontSize)
    : label_(std::move(label)), style_(style), fontSize_(fontSize) {}

void UIButton::setBounds(const sf::FloatRect& bounds) {
    bounds_ = bounds;
}

sf::FloatRect UIButton::getBounds() const noexcept {
    return bounds_;
}

void UIButton::setLabel(const std::string& label) {
    label_ = label;
}

const std::string& UIButton::getLabel() const noexcept {
    return label_;
}

void UIButton::setStyle(ButtonStyle style) noexcept {
    style_ = style;
}

void UIButton::setEnabled(bool enabled) noexcept {
    enabled_ = enabled;
    if (!enabled_) {
        hovered_ = false;
        pressed_ = false;
    }
}

bool UIButton::isEnabled() const noexcept {
    return enabled_;
}

void UIButton::setActive(bool active) noexcept {
    active_ = active;
}

bool UIButton::isActive() const noexcept {
    return active_;
}

bool UIButton::contains(sf::Vector2f point) const noexcept {
    return bounds_.contains(point);
}

void UIButton::handleMouseMove(sf::Vector2f point) noexcept {
    if (!enabled_) {
        hovered_ = false;
        return;
    }
    hovered_ = bounds_.contains(point);
}

bool UIButton::handleMousePress(sf::Vector2f point) noexcept {
    if (!enabled_) {
        return false;
    }
    if (bounds_.contains(point)) {
        pressed_ = true;
        return true;
    }
    return false;
}

bool UIButton::handleMouseRelease(sf::Vector2f point) noexcept {
    const bool triggered = enabled_ && pressed_ && bounds_.contains(point);
    pressed_ = false;
    hovered_ = enabled_ && bounds_.contains(point);
    return triggered;
}

sf::Color UIButton::resolveFillColor() const noexcept {
    if (!enabled_) {
        return UITheme::kButtonDisabled;
    }
    if (pressed_) {
        switch (style_) {
            case ButtonStyle::Primary:
            case ButtonStyle::Success:
                return UITheme::kSecondaryCopper;
            default:
                return UITheme::kButtonPressed;
        }
    }
    if (active_) {
        return UITheme::kSecondaryFlame;
    }
    switch (style_) {
        case ButtonStyle::Primary:
            return hovered_ ? UITheme::kAccentCyanHover : UITheme::kSecondaryFlame;
        case ButtonStyle::Success:
            return hovered_ ? UITheme::kSecondaryFlame : UITheme::kSecondaryCopper;
        case ButtonStyle::Warning:
            return hovered_ ? UITheme::kSecondaryCopper : sf::Color(253, 243, 236);
        case ButtonStyle::Accent:
            return hovered_ ? UITheme::kButtonHover : UITheme::kButtonBg;
        case ButtonStyle::Secondary:
        default:
            return hovered_ ? UITheme::kButtonHover : UITheme::kButtonBg;
    }
}

sf::Color UIButton::resolveBorderColor() const noexcept {
    if (!enabled_) {
        return UITheme::kGridLine;
    }
    if (active_ || hovered_) {
        switch (style_) {
            case ButtonStyle::Primary:
            case ButtonStyle::Success:
                return UITheme::kCopperSoft;
            default:
                return UITheme::kSecondaryCopper;
        }
    }
    switch (style_) {
        case ButtonStyle::Primary:
            return UITheme::kSecondaryFlame;
        case ButtonStyle::Success:
        case ButtonStyle::Warning:
            return UITheme::kSecondaryCopper;
        default:
            return UITheme::kPanelBorder;
    }
}

void UIButton::draw(sf::RenderTarget& target, const sf::Font* font) const {
    shape_.setPosition(bounds_.position);
    shape_.setSize(bounds_.size);
    shape_.setFillColor(resolveFillColor());
    shape_.setOutlineThickness(active_ || hovered_ ? 1.5F : 1.0F);
    shape_.setOutlineColor(resolveBorderColor());
    target.draw(shape_);

    const sf::Vector2f center{
        bounds_.position.x + bounds_.size.x * 0.5F,
        bounds_.position.y + bounds_.size.y * 0.5F
    };
    const bool filledAccent =
        enabled_ &&
        (active_ || style_ == ButtonStyle::Primary || style_ == ButtonStyle::Success ||
         (style_ == ButtonStyle::Warning && hovered_));
    const sf::Color textColor =
        !enabled_ ? UITheme::kTextMuted
                  : (filledAccent ? UITheme::kTextOnAccent : UITheme::kTextPrimary);
    UIComponents::drawCenteredText(target, font, label_, center, fontSize_, textColor, false);
}

// -----------------------------------------------------------------------------
// UIPanel
// -----------------------------------------------------------------------------
UIPanel::UIPanel(std::string title) : title_(std::move(title)) {}

void UIPanel::setTitle(const std::string& title) {
    title_ = title;
}

void UIPanel::setBounds(const sf::FloatRect& bounds) {
    bounds_ = bounds;
}

sf::FloatRect UIPanel::getBounds() const noexcept {
    return bounds_;
}

sf::FloatRect UIPanel::getContentBounds() const noexcept {
    const float headerH = title_.empty() ? 0.0F : UITheme::kPanelHeaderHeight;
    return sf::FloatRect{
        {bounds_.position.x + UITheme::kPanelPadding,
         bounds_.position.y + headerH + UITheme::kPanelPadding * 0.75F},
        {std::max(0.0F, bounds_.size.x - 2.0F * UITheme::kPanelPadding),
         std::max(0.0F, bounds_.size.y - headerH - 1.5F * UITheme::kPanelPadding)}
    };
}

void UIPanel::draw(sf::RenderTarget& target, const sf::Font* font) const {
    bodyShape_.setPosition(bounds_.position);
    bodyShape_.setSize(bounds_.size);
    bodyShape_.setFillColor(UITheme::kPanelBg);
    bodyShape_.setOutlineThickness(1.0F);
    bodyShape_.setOutlineColor(UITheme::kPanelBorder);
    target.draw(bodyShape_);

    if (!title_.empty()) {
        headerShape_.setPosition(bounds_.position);
        headerShape_.setSize({bounds_.size.x, UITheme::kPanelHeaderHeight});
        headerShape_.setFillColor(UITheme::kPanelHeaderBg);
        headerShape_.setOutlineThickness(0.0F);
        target.draw(headerShape_);

        UIComponents::drawText(
            target,
            font,
            title_,
            {bounds_.position.x + UITheme::kPanelPadding,
             bounds_.position.y + 7.0F},
            13U,
            UITheme::kCopperSoft,
            false
        );
    }
}

// -----------------------------------------------------------------------------
// UITextField
// -----------------------------------------------------------------------------
UITextField::UITextField(std::string initialText, std::size_t maxLength)
    : text_(std::move(initialText)), maxLength_(maxLength) {}

void UITextField::setBounds(const sf::FloatRect& bounds) {
    bounds_ = bounds;
}

sf::FloatRect UITextField::getBounds() const noexcept {
    return bounds_;
}

void UITextField::setText(const std::string& text) {
    text_ = text;
}

const std::string& UITextField::getText() const noexcept {
    return text_;
}

void UITextField::setFocused(bool focused) noexcept {
    focused_ = focused;
}

bool UITextField::isFocused() const noexcept {
    return focused_;
}

void UITextField::setInvalid(bool invalid) noexcept {
    invalid_ = invalid;
}

bool UITextField::handleClick(sf::Vector2f point) noexcept {
    focused_ = bounds_.contains(point);
    return focused_;
}

bool UITextField::handleTextEntered(std::uint32_t unicode) {
    if (!focused_) {
        return false;
    }

    if (unicode == 8U) { // Backspace
        handleBackspace();
        return true;
    }

    // Accept printable ASCII characters useful for target index lists
    if (unicode >= 32U && unicode < 127U) {
        const char ch = static_cast<char>(unicode);
        const bool allowed =
            (ch >= '0' && ch <= '9') || ch == ',' || ch == ' ' || ch == ';';
        if (allowed && text_.size() < maxLength_) {
            text_.push_back(ch);
            invalid_ = false;
            return true;
        }
    }
    return false;
}

void UITextField::handleBackspace() {
    if (!text_.empty()) {
        text_.pop_back();
        invalid_ = false;
    }
}

void UITextField::draw(sf::RenderTarget& target, const sf::Font* font) const {
    boxShape_.setPosition(bounds_.position);
    boxShape_.setSize(bounds_.size);
    boxShape_.setFillColor(UITheme::kInputBg);
    boxShape_.setOutlineThickness(focused_ ? 1.5F : 1.0F);
    if (invalid_) {
        boxShape_.setOutlineColor(UITheme::kDangerRed);
    } else if (focused_) {
        boxShape_.setOutlineColor(UITheme::kInputFocusBorder);
    } else {
        boxShape_.setOutlineColor(UITheme::kPanelBorder);
    }
    target.draw(boxShape_);

    const std::string display = focused_ ? (text_ + "|") : text_;
    UIComponents::drawText(
        target,
        font,
        display.empty() ? "e.g. 2, 5, 7" : display,
        {bounds_.position.x + 8.0F, bounds_.position.y + 6.0F},
        13U,
        display.empty() ? UITheme::kTextMuted : UITheme::kTextPrimary,
        false
    );
}

// -----------------------------------------------------------------------------
// UIComponents helpers
// -----------------------------------------------------------------------------
bool UIComponents::loadBestAvailableFont(sf::Font& outFont, std::string& outLoadedPath) {
    // 1. Check project assets/fonts directory first (supports bundled custom fonts).
    static constexpr std::array<const char*, 2> kAssetFontDirs = {
        "assets/fonts",
        "../assets/fonts"
    };

    for (const char* dir : kAssetFontDirs) {
        std::error_code ec;
        if (!std::filesystem::exists(dir, ec) || !std::filesystem::is_directory(dir, ec)) {
            continue;
        }
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (ec || !entry.is_regular_file()) {
                continue;
            }
            const std::string ext = entry.path().extension().string();
            if (ext == ".ttf" || ext == ".otf" || ext == ".TTF" || ext == ".OTF") {
                if (outFont.openFromFile(entry.path())) {
                    outLoadedPath = entry.path().string();
                    return true;
                }
            }
        }
    }

    // 2. Portable standard OS font fallbacks across Windows, Linux, and macOS.
    static constexpr std::array<const char*, 8> kSystemFontFallbacks = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/SFNS.ttf"
    };

    for (const char* candidate : kSystemFontFallbacks) {
        std::error_code ec;
        if (std::filesystem::exists(candidate, ec) && !ec) {
            if (outFont.openFromFile(candidate)) {
                outLoadedPath = candidate;
                return true;
            }
        }
    }

    outLoadedPath.clear();
    return false;
}

void UIComponents::drawText(
    sf::RenderTarget& target,
    const sf::Font* font,
    const std::string& content,
    sf::Vector2f position,
    unsigned int characterSize,
    sf::Color color,
    bool /*bold*/
) {
    if (font == nullptr || content.empty()) {
        return;
    }

    // Keep font style uniform (Regular) across the entire interface.
    sf::Text text(*font, content, characterSize);
    text.setFillColor(color);
    text.setPosition(position);
    target.draw(text);
}

void UIComponents::drawCenteredText(
    sf::RenderTarget& target,
    const sf::Font* font,
    const std::string& content,
    sf::Vector2f center,
    unsigned int characterSize,
    sf::Color color,
    bool /*bold*/
) {
    if (font == nullptr || content.empty()) {
        return;
    }

    sf::Text text(*font, content, characterSize);
    text.setFillColor(color);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x * 0.5F,
        bounds.position.y + bounds.size.y * 0.5F
    });
    text.setPosition(center);
    target.draw(text);
}

void UIComponents::drawRightAlignedText(
    sf::RenderTarget& target,
    const sf::Font* font,
    const std::string& content,
    sf::Vector2f rightTop,
    unsigned int characterSize,
    sf::Color color,
    bool /*bold*/
) {
    if (font == nullptr || content.empty()) {
        return;
    }

    sf::Text text(*font, content, characterSize);
    text.setFillColor(color);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setPosition({rightTop.x - bounds.size.x - bounds.position.x, rightTop.y});
    target.draw(text);
}

std::string UIComponents::formatFixed(double value, int decimals) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(decimals) << value;
    return oss.str();
}

std::string UIComponents::formatPercent(double probability, int decimals) {
    return formatFixed(probability * 100.0, decimals) + "%";
}

} // namespace gsv
