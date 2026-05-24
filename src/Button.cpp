#include "Button.hpp"

namespace {
    const sf::Color ButtonFill(248, 250, 252);
    const sf::Color ButtonHover(239, 246, 255);
    const sf::Color ButtonSelected(37, 99, 235);
    const sf::Color ButtonBorder(203, 213, 225);
    const sf::Color ButtonDisabled(226, 232, 240);
    const sf::Color TextDark(15, 23, 42);
    const sf::Color TextMuted(100, 116, 139);
}

UiButton::UiButton()
    : selected(false),
      enabled(true) {}

UiButton::UiButton(const std::string& buttonId,
                   const std::string& buttonLabel,
                   float x,
                   float y,
                   float width,
                   float height)
    : id(buttonId),
      label(buttonLabel),
      bounds(x, y, width, height),
      selected(false),
      enabled(true) {}

bool UiButton::contains(const sf::Vector2f& point) const {
    return enabled && bounds.contains(point);
}

void UiButton::draw(sf::RenderTarget& target,
                    const sf::Font& font,
                    const sf::Vector2f& mousePosition) const {
    sf::RectangleShape shape(sf::Vector2f(bounds.width, bounds.height));
    shape.setPosition(bounds.left, bounds.top);

    if (!enabled) {
        shape.setFillColor(ButtonDisabled);
    } else if (selected) {
        shape.setFillColor(ButtonSelected);
    } else if (bounds.contains(mousePosition)) {
        shape.setFillColor(ButtonHover);
    } else {
        shape.setFillColor(ButtonFill);
    }

    shape.setOutlineThickness(1.f);
    shape.setOutlineColor(selected ? ButtonSelected : ButtonBorder);
    target.draw(shape);

    sf::Text text(label, font, 13);
    text.setFillColor(!enabled ? TextMuted : (selected ? sf::Color::White : TextDark));
    sf::FloatRect textBounds = text.getLocalBounds();
    text.setPosition(bounds.left + (bounds.width - textBounds.width) / 2.f - textBounds.left,
                     bounds.top + (bounds.height - textBounds.height) / 2.f - textBounds.top - 1.f);
    target.draw(text);
}
