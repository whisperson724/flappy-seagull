#pragma once

#include <flappy/Game.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace flappy
{
    class Renderer
    {
    public:
        void draw(sf::RenderTarget& target, const Game& game) const;

    private:
        void drawTower(sf::RenderTarget& target, float x, float y, float height, bool upper) const;
        void drawGate(sf::RenderTarget& target, const Gate& gate) const;
        void drawBird(sf::RenderTarget& target, const Bird& bird) const;
        void drawHud(sf::RenderTarget& target, const Game& game) const;
        void drawOverlay(sf::RenderTarget& target, const Game& game) const;

        sf::Texture background_{"assets/textures/background.png"};
        sf::Texture pipeBody_{"assets/textures/pipebottom.png"};
        sf::Texture pipeCap_{"assets/textures/pipetop.png"};
        sf::Texture birdSheet_{"assets/textures/birdsheet.png"};
    };
}
