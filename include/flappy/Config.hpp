#pragma once

namespace flappy
{
    // All world measurements are in logical pixels, seconds, or both.
    namespace config
    {
        inline constexpr float worldWidth = 540.0f;
        inline constexpr float worldHeight = 720.0f;

        inline constexpr float ceiling = 58.0f;
        inline constexpr float floor = 650.0f;

        inline constexpr float playerX = 143.0f;
        inline constexpr float playerStartY = 350.0f;
        inline constexpr float playerRadius = 17.0f;

        inline constexpr float gravity = 1050.0f;
        inline constexpr float flapVelocity = -365.0f;
        inline constexpr float terminalVelocity = 600.0f;

        inline constexpr float gateWidth = 76.0f;
        inline constexpr float gateSpacing = 255.0f;
        inline constexpr float initialGap = 190.0f;
        inline constexpr float minimumGap = 145.0f;
        inline constexpr float gapReductionPerPoint = 1.6f;
        inline constexpr float gateMinimumHeight = 72.0f;
        inline constexpr float maximumGapCenterShift = 108.0f;
        inline constexpr float spawnX = worldWidth + 45.0f;

        inline constexpr float initialSpeed = 180.0f;
        inline constexpr float maximumSpeed = 330.0f;
        inline constexpr float speedIncreasePerPoint = 4.5f;

        inline constexpr float fixedStep = 1.0f / 120.0f;
        inline constexpr double maximumFrameTime = 0.1;

        inline constexpr int birdFrameCount = 4;
        inline constexpr int birdFrameSize = 32;
        inline constexpr float birdFrameDuration = 0.06f;
    }
}
