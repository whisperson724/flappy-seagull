#include <flappy/Config.hpp>
#include <flappy/Game.hpp>
#include <flappy/Renderer.hpp>

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>

#include <algorithm>
#include <exception>
#include <iostream>
#include <optional>

namespace
{
    void updateViewport(sf::RenderWindow& window, sf::View& view)
    {
        using namespace flappy;

        const sf::Vector2u size = window.getSize();

        // A minimized window can report a zero dimension.
        if (size.x == 0 || size.y == 0)
        {
            return;
        }

        const float windowRatio = static_cast<float>(size.x) / static_cast<float>(size.y);

        const float gameRatio = config::worldWidth / config::worldHeight;

        float viewportWidth = 1.0f;
        float viewportHeight = 1.0f;

        if (windowRatio > gameRatio)
        {
            viewportWidth = gameRatio / windowRatio;
        }
        else
        {
            viewportHeight = windowRatio / gameRatio;
        }

        const sf::Vector2f viewportPosition((1.0f - viewportWidth) / 2.0f, (1.0f - viewportHeight) / 2.0f);

        const sf::Vector2f viewportSize(viewportWidth, viewportHeight);

        // Letterbox on resize instead of stretching or changing game physics.
        view.setViewport(sf::FloatRect(viewportPosition, viewportSize));

        window.setView(view);
    }

    void handleKey(sf::RenderWindow& window, flappy::Game& game, sf::Keyboard::Scancode key)
    {
        switch (key)
        {
            case sf::Keyboard::Scancode::Escape:
                window.close();
                break;

            case sf::Keyboard::Scancode::Space:
            case sf::Keyboard::Scancode::Up:
                game.flap();
                break;

            case sf::Keyboard::Scancode::P:
                game.togglePause();
                break;

            case sf::Keyboard::Scancode::R:
                game.restart();
                break;

            default:
                break;
        }
    }

    void processEvents(sf::RenderWindow& window, sf::View& view, flappy::Game& game)
    {
        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
                return;
            }

            if (event->is<sf::Event::Resized>())
            {
                updateViewport(window, view);
            }
            else if (event->is<sf::Event::FocusLost>())
            {
                game.pause();
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                handleKey(window, game, keyPressed->scancode);

                if (!window.isOpen())
                {
                    return;
                }
            }
            else if (const auto* clicked = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (clicked->button == sf::Mouse::Button::Left)
                {
                    game.flap();
                }
            }
        }
    }
}

int main() try
{
    using namespace flappy;

    const sf::Vector2u initialSize(
        static_cast<unsigned int>(config::worldWidth),
        static_cast<unsigned int>(config::worldHeight)
    );

    sf::RenderWindow window(sf::VideoMode(initialSize), "Flappy Seagull");

    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);

    const sf::Vector2f logicalPosition(0.0f, 0.0f);
    const sf::Vector2f logicalSize(config::worldWidth, config::worldHeight);

    sf::View view(sf::FloatRect(logicalPosition, logicalSize));
    updateViewport(window, view);

    Game game;
    const Renderer renderer;

    const sf::SoundBuffer scoreBuffer("assets/sounds/score.wav");
    const sf::SoundBuffer deathBuffer("assets/sounds/death.wav");

    sf::Sound scoreSound(scoreBuffer);
    sf::Sound deathSound(deathBuffer);

    scoreSound.setVolume(50.0f);
    deathSound.setVolume(50.0f);

    sf::Clock frameClock;
    double accumulator = 0.0;

    while (window.isOpen())
    {
        // Prevent excessive catch-up steps after a debugger stop or a stall.
        const double frameTime = std::min(
            frameClock.restart().asSeconds(),
            static_cast<float>(config::maximumFrameTime)
        );

        const GameState previousState = game.state();

        processEvents(window, view, game);

        if (!window.isOpen())
        {
            break;
        }

        if (game.state() == GameState::Playing && previousState == GameState::Playing)
        {
            accumulator += frameTime;

            // Physics and collision are independent of rendering frame rate.
            while (accumulator >= config::fixedStep)
            {
                const unsigned int previousScore = game.score();

                game.update(config::fixedStep);

                accumulator -= config::fixedStep;

                if (game.score() > previousScore)
                {
                    scoreSound.play();
                }

                if (game.state() == GameState::GameOver)
                {
                    deathSound.play();
                }

                if (game.state() != GameState::Playing)
                {
                    accumulator = 0.0;
                    break;
                }
            }

        }
        else
        {
            // Dont accumulate time while on a menu, paused, or game over.
            accumulator = 0.0;
        }

        window.clear(sf::Color(12, 15, 31));
        renderer.draw(window, game);
        window.display();
    }

    return 0;
}
catch (const std::exception& error)
{
    std::cerr << "Flappy Seagull: " << error.what() << '\n';
    return 1;
}
