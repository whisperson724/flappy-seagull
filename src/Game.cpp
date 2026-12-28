#include <flappy/Config.hpp>
#include <flappy/Game.hpp>

#include <algorithm>
#include <cmath>

namespace flappy
{
    bool circleIntersectsRectangle(float centerX, float centerY, float radius, const Rectangle& rectangle)
    {
        // The closest point inside the rectangle to the circle's center.
        const float nearestX = std::clamp(centerX, rectangle.x, rectangle.x + rectangle.width);

        const float nearestY = std::clamp(centerY, rectangle.y, rectangle.y + rectangle.height);

        const float differenceX = centerX - nearestX;
        const float differenceY = centerY - nearestY;

        return differenceX * differenceX + differenceY * differenceY
            <= radius * radius;
    }

    Game::Game() : Game(std::random_device()())
    {
    }

    Game::Game(std::uint32_t seed) : randomEngine_(seed)
    {
        restart();
    }

    void Game::restart()
    {
        state_ = GameState::Ready;

        bird_ = Bird{};

        gates_.clear();
        score_ = 0;
        distanceTravelled_ = 0.0f;
        previousGapCenter_ = config::playerStartY;

        // The first obstacle starts off-screen, giving the player time to react.
        spawnGate(config::spawnX);
    }

    void Game::flap()
    {
        if (state_ == GameState::Paused)
        {
            return;
        }

        if (state_ == GameState::GameOver)
        {
            restart();
        }

        if (state_ == GameState::Ready)
        {
            state_ = GameState::Playing;
        }

        // Replace vertical velocity instead of accumulating unlimited impulses.
        bird_.velocityY = config::flapVelocity;

        bird_.animationTime = 0.0f;
        bird_.isFlapping = true;
    }

    void Game::togglePause()
    {
        if (state_ == GameState::Playing)
        {
            state_ = GameState::Paused;
        }
        else if (state_ == GameState::Paused)
        {
            state_ = GameState::Playing;
        }
    }

    void Game::pause()
    {
        if (state_ == GameState::Playing)
        {
            state_ = GameState::Paused;
        }
    }

    void Game::update(float deltaTime)
    {
        if (state_ != GameState::Playing || deltaTime <= 0.0f)
        {
            return;
        }

        if (bird_.isFlapping)
        {
            bird_.animationTime += deltaTime;

            if (bird_.animationTime >= config::birdFrameCount * config::birdFrameDuration)
            {
                bird_.animationTime = 0.0f;
                bird_.isFlapping = false;
            }
        }

        // Semi-implicit Euler integration: update velocity before position.
        bird_.velocityY = std::min(bird_.velocityY + config::gravity * deltaTime, config::terminalVelocity);

        bird_.y += bird_.velocityY * deltaTime;

        moveGates(deltaTime);

        // Check collisions before points so a fatal contact cannot score.
        if (hasCollision())
        {
            bird_.y = std::clamp(bird_.y, config::ceiling + config::playerRadius,
                    config::floor - config::playerRadius);

            state_ = GameState::GameOver;
            return;
        }

        awardPoints();
        removeOldGates();
    }

    void Game::spawnGate(float x)
    {
        const float gapSize = std::max(
            config::minimumGap,
            config::initialGap
                - static_cast<float>(score_) * config::gapReductionPerPoint
        );

        const float halfGap = gapSize / 2.0f;

        // Keep both sides of the opening within the playable area.
        const float minimumCenter = config::ceiling + config::gateMinimumHeight + halfGap;

        const float maximumCenter = config::floor - config::gateMinimumHeight - halfGap;

        const float lowerLimit = std::max(
            minimumCenter,
            previousGapCenter_ - config::maximumGapCenterShift
        );

        const float upperLimit = std::min(
            maximumCenter,
            previousGapCenter_ + config::maximumGapCenterShift
        );

        // Bound the change in height between adjacent obstacles.
        // Normalize the standardized engine output directly so seeded tests
        // do not depend on a library-specific uniform distribution algorithm.
        const double randomUnit =
            static_cast<double>(randomEngine_() - std::mt19937::min())
            / static_cast<double>(std::mt19937::max() - std::mt19937::min());

        const float center =
            lowerLimit + (upperLimit - lowerLimit) * static_cast<float>(randomUnit);

        Gate gate;
        gate.x = x;
        gate.gapTop = center - halfGap;
        gate.gapBottom = center + halfGap;

        gates_.push_back(gate);
        previousGapCenter_ = center;
    }

    void Game::moveGates(float deltaTime)
    {
        const float movement = speed() * deltaTime;

        distanceTravelled_ += movement;

        for (Gate& gate : gates_)
        {
            gate.x -= movement;
        }

        // New obstacles are spaced by distance rather than elapsed time.
        while (gates_.back().x <= config::spawnX - config::gateSpacing)
        {
            spawnGate(gates_.back().x + config::gateSpacing);
        }
    }

    bool Game::hasCollision() const
    {
        if (bird_.y - config::playerRadius <= config::ceiling || bird_.y + config::playerRadius >= config::floor)
        {
            return true;
        }

        for (const Gate& gate : gates_)
        {
            const Rectangle top
            {
                gate.x,
                config::ceiling,
                config::gateWidth,
                gate.gapTop - config::ceiling
            };

            const Rectangle bottom
            {
                gate.x,
                gate.gapBottom,
                config::gateWidth,
                config::floor - gate.gapBottom
            };

            if (circleIntersectsRectangle(
                    config::playerX,
                    bird_.y,
                    config::playerRadius,
                    top
                )
                || circleIntersectsRectangle(
                    config::playerX,
                    bird_.y,
                    config::playerRadius,
                    bottom
                ))
            {
                return true;
            }
        }

        return false;
    }

    void Game::awardPoints()
    {
        for (Gate& gate : gates_)
        {
            if (!gate.scored
                && gate.x + config::gateWidth < config::playerX - config::playerRadius)
            {
                gate.scored = true;
                ++score_;

                bestScore_ = std::max(bestScore_, score_);
            }
        }
    }

    void Game::removeOldGates()
    {
        while (!gates_.empty() && gates_.front().x + config::gateWidth < 0.0f)
        {
            gates_.pop_front();
        }
    }

    GameState Game::state() const
    {
        return state_;
    }

    const Bird& Game::bird() const
    {
        return bird_;
    }

    const std::deque<Gate>& Game::gates() const
    {
        return gates_;
    }

    unsigned int Game::score() const
    {
        return score_;
    }

    unsigned int Game::bestScore() const
    {
        return bestScore_;
    }

    float Game::speed() const
    {
        return std::min(
            config::maximumSpeed,
            config::initialSpeed
                + static_cast<float>(score_) * config::speedIncreasePerPoint
        );
    }

    float Game::distanceTravelled() const
    {
        return distanceTravelled_;
    }
}
