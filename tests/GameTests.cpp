#include <flappy/Game.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    using namespace flappy;

    void require(bool condition, std::string_view message)
    {
        if (!condition)
        {
            throw std::runtime_error(std::string(message));
        }
    }

    bool nearlyEqual(float first, float second)
    {
        return std::abs(first - second) < 0.01f;
    }

    void testCollisionGeometry()
    {
        const Rectangle rectangle
        {
            10.0f,
            10.0f,
            20.0f,
            20.0f
        };

        require(
            circleIntersectsRectangle(20.0f, 20.0f, 4.0f, rectangle),
            "A circle inside the rectangle must collide"
        );

        require(
            circleIntersectsRectangle(5.0f, 20.0f, 5.0f, rectangle),
            "Tangential edge contact must collide"
        );

        require(
            circleIntersectsRectangle(7.0f, 6.0f, 5.0f, rectangle),
            "Tangential corner contact must collide"
        );

        require(
            !circleIntersectsRectangle(5.0f, 5.0f, 5.0f, rectangle),
            "Overlapping bounding boxes alone must not imply collision"
        );

        require(
            !circleIntersectsRectangle(100.0f, 100.0f, 5.0f, rectangle),
            "A distant circle must not collide"
        );
    }

    void testReadyAndFlap()
    {
        Game game(42);

        require(game.state() == GameState::Ready, "Initial state must be Ready");
        require(game.score() == 0, "Initial score must be zero");
        require(game.gates().size() == 1, "A new flight must have an initial gate");

        const float originalY = game.bird().y;
        const float originalX = game.gates().front().x;

        game.update(config::fixedStep);

        require(nearlyEqual(game.bird().y, originalY), "A ready bird must not fall");
        require(nearlyEqual(game.gates().front().x, originalX), "Ready gates must not move");

        game.flap();

        require(game.state() == GameState::Playing, "A flap must start the flight");

        require(
            nearlyEqual(game.bird().velocityY, config::flapVelocity),
            "Flapping must set the correct upwards velocity"
        );

        game.update(config::fixedStep);

        require(game.bird().y < originalY, "The first flap must move the bird upwards");

        require(
            game.bird().velocityY > config::flapVelocity,
            "Gravity must increase vertical velocity"
        );

        require(game.gates().front().x < originalX, "A playing gate must move left");

        game.flap();

        require(
            nearlyEqual(game.bird().velocityY, config::flapVelocity),
            "Repeated flaps must replace, rather than add to, the velocity"
        );
    }

    void testPause()
    {
        Game game(42);
        game.flap();
        game.update(config::fixedStep);
        game.pause();

        require(game.state() == GameState::Paused, "Pause must change the state");

        const float originalY = game.bird().y;
        const float originalVelocity = game.bird().velocityY;
        const float originalDistance = game.distanceTravelled();

        game.update(config::fixedStep);
        game.flap();

        require(nearlyEqual(game.bird().y, originalY), "Pause must freeze position");

        require(
            nearlyEqual(game.bird().velocityY, originalVelocity),
            "Pause must freeze velocity and ignore flaps"
        );

        require(
            nearlyEqual(game.distanceTravelled(), originalDistance),
            "Pause must freeze obstacles and scenery"
        );

        game.togglePause();

        require(game.state() == GameState::Playing, "Toggle must resume the game");

        game.update(config::fixedStep);

        require(!nearlyEqual(game.bird().y, originalY), "A resumed bird must move");
    }

    void testBoundaryAndRestart()
    {
        Game game(42);
        game.flap();

        // With no additional flap, gravity eventually drives the bird into
        // the lower boundary.
        for (int step = 0; step < 500 && game.state() == GameState::Playing; ++step)
        {
            game.update(config::fixedStep);
        }

        require(game.state() == GameState::GameOver, "Missing a flap must end the run");
        require(game.score() == 0, "Death before the first gate must not score");

        require(
            nearlyEqual(game.bird().y, config::floor - config::playerRadius),
            "The dead bird must remain inside the visible play area"
        );

        game.flap();

        require(game.state() == GameState::Playing, "A flap after death must restart");
        require(nearlyEqual(game.bird().y, config::playerStartY), "Retry must reset position");
        require(game.score() == 0, "Retry must reset score");

        // Repeated flaps should also hit the upper lethal boundary.
        for (int step = 0; step < 150 && game.state() == GameState::Playing; ++step)
        {
            game.flap();
            game.update(config::fixedStep);
        }

        require(game.state() == GameState::GameOver, "The upper boundary must be lethal");

        require(
            nearlyEqual(game.bird().y, config::ceiling + config::playerRadius),
            "An upper-boundary death must remain visible"
        );

        game.restart();

        require(game.state() == GameState::Ready, "Reset must return to the ready screen");
        require(game.gates().size() == 1, "Reset must discard previous gates");
        require(nearlyEqual(game.distanceTravelled(), 0.0f), "Reset must clear scroll distance");
    }

    float targetHeight(const Game& game)
    {
        for (const Gate& gate : game.gates())
        {
            if (!gate.scored)
            {
                return (gate.gapTop + gate.gapBottom) / 2.0f;
            }
        }

        return config::playerStartY;
    }

    void testFlightAndScoring()
    {
        Game game(12);

        game.flap();

        unsigned int previousScore = 0;

        // A small test pilot steers toward the next gate's vertical center.
        // The game itself contains no automatic flight controller.
        for (int step = 0; step < 36000 && game.score() < 12; ++step)
        {
            require(game.state() == GameState::Playing, "Test pilot must remain alive");

            const float target = targetHeight(game);

            if (game.bird().y > target + 27.0f && game.bird().velocityY >= 0.0f)
            {
                game.flap();
            }

            game.update(config::fixedStep);

            require(game.score() >= previousScore, "Score must never decrease during flight");
            require(game.score() <= previousScore + 1, "One gate must award at most one point");
            require(game.bestScore() == game.score(), "Best score must track new records");

            previousScore = game.score();

            for (const Gate& gate : game.gates())
            {
                const float gap = gate.gapBottom - gate.gapTop;

                require(
                    gap >= config::minimumGap - 0.01f
                        && gap <= config::initialGap + 0.01f,
                    "Every opening must remain within its configured limits"
                );

                require(
                    gate.gapTop >= config::ceiling + config::gateMinimumHeight - 0.01f,
                    "Top gate must remain inside the permitted range"
                );

                require(
                    gate.gapBottom <= config::floor - config::gateMinimumHeight + 0.01f,
                    "Bottom gate must remain inside the permitted range"
                );

                if (gate.scored)
                {
                    require(
                        gate.x + config::gateWidth < config::playerX - config::playerRadius,
                        "A scored gate must be fully behind the bird"
                    );
                }
            }

            for (std::size_t index = 1; index < game.gates().size(); ++index)
            {
                require(
                    nearlyEqual(game.gates()[index].x - game.gates()[index - 1].x, config::gateSpacing),
                    "Adjacent obstacles must retain constant horizontal spacing"
                );
            }
        }

        require(game.score() == 12, "The test pilot must pass twelve gates");
        require(game.speed() > config::initialSpeed, "Difficulty must increase after scoring");

        game.restart();

        require(game.score() == 0, "A restart must reset current points");
        require(game.bestScore() == 12, "A restart must preserve the session's record");
        require(nearlyEqual(game.speed(), config::initialSpeed), "Difficulty must reset");
    }

    void testGateCollision()
    {
        Game game(42);

        game.flap();

        // Maintain altitude well outside the first gate's opening without
        // intentionally touching the ceiling or floor.
        const float firstGapTop = game.gates().front().gapTop;
        const float firstGapBottom = game.gates().front().gapBottom;
        const float midpoint = (config::ceiling + config::floor) / 2.0f;
        const float target = firstGapTop > midpoint - 40.0f ? 145.0f : 565.0f;

        for (int step = 0; step < 900 && game.state() == GameState::Playing; ++step)
        {
            if (game.bird().y > target + 27.0f && game.bird().velocityY >= 0.0f)
            {
                game.flap();
            }

            game.update(config::fixedStep);
        }

        require(game.state() == GameState::GameOver, "A tower collision must end the flight");

        require(
            game.bird().y > config::ceiling + config::playerRadius
                && game.bird().y < config::floor - config::playerRadius,
            "The test must hit a tower rather than a world boundary"
        );

        require(
            game.bird().y < firstGapTop || game.bird().y > firstGapBottom,
            "The bird's flight must be outside the first opening"
        );

        require(game.score() == 0, "A fatal tower collision must not award points");
    }
}

int main()
{
    try
    {
        testCollisionGeometry();
        testReadyAndFlap();
        testPause();
        testBoundaryAndRestart();
        testFlightAndScoring();
        testGateCollision();

        std::cout << "All Flappy Seagull simulation tests passed.\n";
        return EXIT_SUCCESS;
    }
    catch (const std::exception& exception)
    {
        std::cerr << "Test failure: " << exception.what() << '\n';
        return EXIT_FAILURE;
    }
}
