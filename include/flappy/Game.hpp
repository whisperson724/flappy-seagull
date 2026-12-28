#pragma once

#include <flappy/Config.hpp>

#include <cstdint>
#include <deque>
#include <random>

namespace flappy
{
    enum class GameState
    {
        Ready,
        Playing,
        Paused,
        GameOver
    };

    struct Bird
    {
        float y = config::playerStartY;
        float velocityY = 0.0f;

        float animationTime = 0.0f;
        bool isFlapping = false;
    };

    struct Gate
    {
        float x = 0.0f;
        float gapTop = 0.0f;
        float gapBottom = 0.0f;
        bool scored = false;
    };

    struct Rectangle
    {
        float x;
        float y;
        float width;
        float height;
    };

    // Exposed as a free function so the exact collision logic is testable.
    bool circleIntersectsRectangle(float centerX, float centerY, float radius, const Rectangle& rectangle);

    class Game
    {
    public:
        Game();
        explicit Game(std::uint32_t seed);

        void restart();
        void flap();
        void togglePause();
        void pause();
        void update(float deltaTime);

        GameState state() const;
        const Bird& bird() const;
        const std::deque<Gate>& gates() const;
        unsigned int score() const;
        unsigned int bestScore() const;
        float speed() const;
        float distanceTravelled() const;

    private:
        void spawnGate(float x);
        void moveGates(float deltaTime);
        bool hasCollision() const;
        void awardPoints();
        void removeOldGates();

        std::mt19937 randomEngine_;
        GameState state_ = GameState::Ready;
        Bird bird_;
        std::deque<Gate> gates_;
        unsigned int score_ = 0;
        unsigned int bestScore_ = 0;
        float distanceTravelled_ = 0.0f;
        float previousGapCenter_ = config::playerStartY;
    };
}
