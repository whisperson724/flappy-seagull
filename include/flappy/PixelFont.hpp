#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <string_view>

namespace flappy
{
    // A small original, asset-free, uppercase 5-by-7 bitmap typeface.
    // One logical glyph pixel has the size supplied by the scale argument.
    float textWidth(std::string_view text, float scale);

    void drawText(sf::RenderTarget& target, std::string_view text, float x, float y, float scale, sf::Color color);

    void drawCenteredText(sf::RenderTarget& target, std::string_view text,
            float centerX, float y, float scale, sf::Color color);
}
