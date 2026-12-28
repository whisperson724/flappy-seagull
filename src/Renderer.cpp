#include <flappy/Renderer.hpp>
#include <flappy/PixelFont.hpp>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>
#include <string>

namespace
{
    namespace palette
    {
        const sf::Color ink(22, 27, 55);
        const sf::Color panel(34, 40, 72);
        const sf::Color panelBorder(89, 110, 157);
        const sf::Color paper(242, 248, 255);
        const sf::Color muted(169, 189, 222);
        const sf::Color amber(255, 192, 118);
        const sf::Color mint(103, 241, 221);
    }

    void drawRectangle(sf::RenderTarget& target, float x, float y, float width, float height, sf::Color color)
    {
        sf::RectangleShape rectangle(sf::Vector2f(width, height));
        rectangle.setPosition(sf::Vector2f(x, y));
        rectangle.setFillColor(color);

        target.draw(rectangle);
    }

    void drawTexture(sf::RenderTarget& target, const sf::Texture& texture,
            float x, float y, float width, float height, bool flipVertically = false)
    {
        const sf::Vector2u textureSize = texture.getSize();
        const float scaleX = width / static_cast<float>(textureSize.x);
        const float scaleY = height / static_cast<float>(textureSize.y);

        sf::Sprite sprite(texture);

        if (flipVertically)
        {
            sprite.setScale(sf::Vector2f(scaleX, -scaleY));
            sprite.setPosition(sf::Vector2f(x, y + height));
        }
        else
        {
            sprite.setScale(sf::Vector2f(scaleX, scaleY));
            sprite.setPosition(sf::Vector2f(x, y));
        }

        target.draw(sprite);
    }

    void drawPanel(sf::RenderTarget& target, float x, float y, float width, float height)
    {
        drawRectangle(target, x + 6.0f, y + 6.0f, width, height, palette::ink);
        drawRectangle(target, x, y, width, height, palette::panelBorder);

        drawRectangle(target, x + 2.0f, y + 2.0f, width - 4.0f, height - 4.0f, palette::panel);
    }
}

namespace flappy
{
    void Renderer::drawTower(sf::RenderTarget& target, float x, float y, float height, bool upper) const
    {
        constexpr float tileSize = 32.0f;
        const float bodyHeight = height - tileSize;
        const float bodyY = upper ? y : y + tileSize;
        const float capY = upper ? y + bodyHeight : y;

        for (float offset = 0.0f; offset < bodyHeight; offset += tileSize)
        {
            const float segmentHeight = std::min(tileSize, bodyHeight - offset);
            drawTexture(target, pipeBody_, x, bodyY + offset, config::gateWidth, segmentHeight);
        }

        drawTexture(target, pipeCap_, x, capY, config::gateWidth, tileSize, upper);
    }

    void Renderer::draw(sf::RenderTarget& target, const Game& game) const
    {
        drawTexture(target, background_, 0.0f, 0.0f, config::worldWidth, config::worldHeight);

        for (const Gate& gate : game.gates())
        {
            drawGate(target, gate);
        }

        drawBird(target, game.bird());
        drawHud(target, game);
        drawOverlay(target, game);
    }

    void Renderer::drawGate(sf::RenderTarget& target, const Gate& gate) const
    {
        drawTower(
            target,
            gate.x,
            config::ceiling,
            gate.gapTop - config::ceiling,
            true
        );

        drawTower(target, gate.x, gate.gapBottom, config::floor - gate.gapBottom, false);
    }

    void Renderer::drawBird(sf::RenderTarget& target, const Bird& bird) const
    {
        int frameIndex = 0;

        if (bird.isFlapping)
        {
            frameIndex = static_cast<int>(bird.animationTime / config::birdFrameDuration);

            frameIndex = std::min(frameIndex, config::birdFrameCount - 1);
        }

        const sf::IntRect textureRect(
            {frameIndex * config::birdFrameSize, 0},
            {config::birdFrameSize, config::birdFrameSize}
        );

        sf::Sprite sprite(birdSheet_, textureRect);

        const float halfSize = config::birdFrameSize / 2.0f;

        const float scale = (config::playerRadius * 2.0f) / config::birdFrameSize;

        sprite.setOrigin(sf::Vector2f(halfSize, halfSize));
        sprite.setScale(sf::Vector2f(scale, scale));

        sprite.setPosition(sf::Vector2f(config::playerX, bird.y));

        target.draw(sprite);
    }

    void Renderer::drawHud(sf::RenderTarget& target, const Game& game) const
    {
        drawRectangle(target, 0.0f, 0.0f, config::worldWidth, config::ceiling, palette::ink);
        drawRectangle(target, 0.0f, config::ceiling - 2.0f, config::worldWidth, 2.0f, palette::panelBorder);

        drawText(target, "SCORE", 14.0f, 12.0f, 2.0f, palette::muted);
        drawText(target, std::to_string(game.score()), 14.0f, 31.0f, 3.0f, palette::paper);

        drawCenteredText(target, "FLAPPY SEAGULL", 270.0f, 23.0f, 2.0f, palette::mint);

        const std::string best = std::to_string(game.bestScore());

        drawText(target, "BEST", config::worldWidth - 14.0f - textWidth("BEST", 2.0f), 12.0f, 2.0f, palette::muted);

        drawText(target, best, config::worldWidth - 14.0f - textWidth(best, 3.0f), 31.0f, 3.0f, palette::amber);

        drawRectangle(target, 0.0f, config::floor, config::worldWidth,
                config::worldHeight - config::floor, palette::ink);

        drawRectangle(target, 0.0f, config::floor, config::worldWidth, 3.0f, palette::amber);

        drawCenteredText(target, "SPACE / CLICK - JUMP",
                config::worldWidth / 2.0f, 667.0f, 2.0f, palette::paper);

        drawCenteredText(target, "P - PAUSE   R - RESET   ESC - QUIT",
                config::worldWidth / 2.0f, 695.0f, 2.0f, palette::muted);
    }

    void Renderer::drawOverlay(sf::RenderTarget& target, const Game& game) const
    {
        const float centerX = config::worldWidth / 2.0f;

        if (game.state() == GameState::Ready)
        {
            drawPanel(target, 43.0f, 116.0f, 454.0f, 178.0f);

            drawCenteredText(target, "FLAPPY SEAGULL", centerX, 141.0f, 5.0f, palette::mint);
            drawCenteredText(target, "PRESS SPACE TO BEGIN", centerX, 262.0f, 2.0f, palette::amber);

            return;
        }

        if (game.state() == GameState::Playing)
        {
            return;
        }

        drawRectangle(target, 0.0f, config::ceiling, config::worldWidth,
                config::floor - config::ceiling, sf::Color(16, 20, 42, 155));

        drawPanel(target, 60.0f, 232.0f, 420.0f, 244.0f);

        if (game.state() == GameState::Paused)
        {
            drawCenteredText(target, "PAUSED", centerX, 271.0f, 5.0f, palette::mint);
            drawCenteredText(target, "PRESS P TO RESUME", centerX, 344.0f, 3.0f, palette::paper);
            drawCenteredText(target, "R TO START OVER", centerX, 401.0f, 2.0f, palette::muted);
        }
        else
        {
            drawCenteredText(target, "FLIGHT OVER", centerX, 260.0f, 4.0f, palette::amber);

            drawCenteredText(target, "SCORE: " + std::to_string(game.score()),
                    centerX, 312.0f, 4.0f, palette::paper);

            drawCenteredText(target, "BEST: " + std::to_string(game.bestScore()),
                    centerX, 359.0f, 3.0f, palette::muted);

            drawCenteredText(target, "SPACE OR CLICK TO RETRY", centerX, 426.0f, 2.0f, palette::mint);
        }
    }
}
