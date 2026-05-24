#ifndef BUTTON_HPP
#define BUTTON_HPP

#include <SFML/Graphics.hpp>
#include <string>

struct UiButton {
    std::string id;
    std::string label;
    sf::FloatRect bounds;
    bool selected;
    bool enabled;

    UiButton();
    UiButton(const std::string& buttonId,
             const std::string& buttonLabel,
             float x,
             float y,
             float width,
             float height);

    bool contains(const sf::Vector2f& point) const;
    void draw(sf::RenderTarget& target,
              const sf::Font& font,
              const sf::Vector2f& mousePosition) const;
};

#endif
