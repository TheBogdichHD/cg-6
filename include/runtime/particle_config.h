#pragma once

#include <glm/glm.hpp>
#include <runtime/app_runtime_types.h>

namespace particle_runtime
{
    namespace config
    {
        constexpr int kSparklerPoolSize = 220;
        constexpr int kSmokePoolSize = 800;
        constexpr int kPortalPoolSize = 1500;
        constexpr int kFireworkBurstPoolSize = 3000;
        constexpr int kCloudPoolSize = 520;
        constexpr int kFireworkRocketPoolSize = 16;
        constexpr int kSnowPoolSize = 40000;

        constexpr int kMaxVisibleParticleInstances =
            kSparklerPoolSize +
            kSmokePoolSize +
            kPortalPoolSize +
            kFireworkBurstPoolSize +
            kCloudPoolSize +
            kFireworkRocketPoolSize +
            kSnowPoolSize;

        constexpr float kSmokeEmitRate = 52.0f;
        constexpr float kPortalEmitRate = 180.0f;

        constexpr glm::vec3 kPortalCenter = glm::vec3(3.2f, 1.2f, -2.2f);
        constexpr float kSnowSwayFrequency = 0.9f;
        constexpr float kSnowSwayAmplitude = 0.08f;

        constexpr float kSparklerSpawnY = 0.6f;
        constexpr float kSparklerPathRadiusMin = 0.20f;
        constexpr float kSparklerPathRadiusMax = 2.40f;
        constexpr float kSparklerMultiplierMin = 170.0f;
        constexpr float kSparklerMultiplierMax = 340.0f;
        constexpr float kSparklerSizeStartMin = 0.035f;
        constexpr float kSparklerSizeStartMax = 0.07f;
        constexpr float kSparklerSizeEnd = 0.01f;
        constexpr float kSparklerColorStartGMin = 0.72f;
        constexpr float kSparklerColorStartGMax = 0.95f;
        constexpr glm::vec4 kSparklerColorEnd = glm::vec4(1.0f, 0.1f, 0.02f, 0.0f);
        constexpr float kSparklerPointSizePixels = 46.0f;
        constexpr float kSparklerTrailAlphaScale = 0.95f;

        constexpr float kSmokeSpawnXZMin = -0.08f;
        constexpr float kSmokeSpawnXZMax = 0.08f;
        constexpr float kSmokeCenterX = -1.2f;
        constexpr float kSmokeSpawnY = 0.55f;
        constexpr float kSmokeCenterZ = 0.9f;
        constexpr float kSmokeVelXMin = -0.2f;
        constexpr float kSmokeVelXMax = 0.2f;
        constexpr float kSmokeVelYMin = 0.35f;
        constexpr float kSmokeVelYMax = 1.1f;
        constexpr float kSmokeVelZMin = -0.2f;
        constexpr float kSmokeVelZMax = 0.2f;
        constexpr float kSmokeLifeMin = 1.7f;
        constexpr float kSmokeLifeMax = 3.0f;
        constexpr float kSmokeSizeStartMin = 0.08f;
        constexpr float kSmokeSizeStartMax = 0.16f;
        constexpr float kSmokeSizeEndMin = 0.25f;
        constexpr float kSmokeSizeEndMax = 0.4f;
        constexpr glm::vec4 kSmokeColorStart = glm::vec4(0.4f, 0.4f, 0.42f, 0.45f);
        constexpr glm::vec4 kSmokeColorEnd = glm::vec4(0.2f, 0.2f, 0.2f, 0.0f);
        constexpr float kSmokeDragFactor = 0.6f;
        constexpr glm::vec3 kSmokeBuoyancy = glm::vec3(0.0f, 0.25f, 0.0f);

        constexpr float kPortalRadiusMin = 0.35f;
        constexpr float kPortalRadiusMax = 1.4f;
        constexpr float kPortalSpawnYOffsetMin = -0.9f;
        constexpr float kPortalSpawnYOffsetMax = 0.9f;
        constexpr float kPortalVelYMin = -0.2f;
        constexpr float kPortalVelYMax = 0.3f;
        constexpr float kPortalSpeedMin = 1.5f;
        constexpr float kPortalSpeedMax = 2.8f;
        constexpr float kPortalLifeMin = 1.2f;
        constexpr float kPortalLifeMax = 2.2f;
        constexpr float kPortalSizeStartMin = 0.035f;
        constexpr float kPortalSizeStartMax = 0.08f;
        constexpr float kPortalSizeEndMin = 0.015f;
        constexpr float kPortalSizeEndMax = 0.03f;
        constexpr glm::vec4 kPortalColorStart = glm::vec4(0.2f, 0.82f, 1.0f, 0.9f);
        constexpr glm::vec4 kPortalColorEnd = glm::vec4(0.0f, 0.2f, 0.7f, 0.0f);
        constexpr float kPortalSwirlStrength = 1.5f;
        constexpr float kPortalPullStrength = 0.7f;

        constexpr float kSnowSpawnXMin = -18.0f;
        constexpr float kSnowSpawnXMax = 18.0f;
        constexpr float kSnowSpawnYMin = 6.5f;
        constexpr float kSnowSpawnYMax = 14.0f;
        constexpr float kSnowSpawnZMin = -18.0f;
        constexpr float kSnowSpawnZMax = 18.0f;
        constexpr float kSnowVelXMin = -0.2f;
        constexpr float kSnowVelXMax = 0.2f;
        constexpr float kSnowVelYMin = -1.4f;
        constexpr float kSnowVelYMax = -0.8f;
        constexpr float kSnowVelZMin = -0.2f;
        constexpr float kSnowVelZMax = 0.2f;
        constexpr float kSnowLifeMin = 5.0f;
        constexpr float kSnowLifeMax = 8.5f;
        constexpr float kSnowSizeMin = 0.028f;
        constexpr float kSnowSizeMax = 0.06f;
        constexpr float kSnowAlphaMin = 0.72f;
        constexpr float kSnowAlphaMax = 0.95f;
        constexpr float kSnowRecycleYThreshold = -0.8f;

        constexpr float kCloudSpawnXMin = -20.0f;
        constexpr float kCloudSpawnXMax = 20.0f;
        constexpr float kCloudSpawnZMin = -20.0f;
        constexpr float kCloudSpawnZMax = 20.0f;
        constexpr float kCloudBand1YMin = 3.0f;
        constexpr float kCloudBand1YMax = 4.4f;
        constexpr float kCloudBand2YMin = 4.8f;
        constexpr float kCloudBand2YMax = 6.2f;
        constexpr float kCloudBand3YMin = 6.6f;
        constexpr float kCloudBand3YMax = 8.2f;
        constexpr float kCloudWindBaseX = 0.090f;
        constexpr float kCloudWindBaseZ = 0.040f;
        constexpr float kCloudWindJitterX = 0.030f;
        constexpr float kCloudWindJitterZ = 0.036f;
        constexpr float kCloudUpdraftMin = -0.004f;
        constexpr float kCloudUpdraftMax = 0.010f;
        constexpr float kCloudLifeMin = 30.0f;
        constexpr float kCloudLifeMax = 60.0f;
        constexpr float kCloudSizeStartMin = 2.6f;
        constexpr float kCloudSizeStartMax = 5.2f;
        constexpr float kCloudSizeEndScaleMin = 1.00f;
        constexpr float kCloudSizeEndScaleMax = 1.08f;
        constexpr float kCloudAlphaMin = 0.10f;
        constexpr float kCloudAlphaMax = 0.32f;
        constexpr glm::vec3 kCloudColorCool = glm::vec3(0.76f, 0.80f, 0.86f);
        constexpr glm::vec3 kCloudColorWarm = glm::vec3(0.88f, 0.86f, 0.82f);

        constexpr float kFireworkRocketSpawnXMin = -6.0f;
        constexpr float kFireworkRocketSpawnXMax = 6.0f;
        constexpr float kFireworkRocketSpawnY = 0.2f;
        constexpr float kFireworkRocketSpawnZMin = -6.0f;
        constexpr float kFireworkRocketSpawnZMax = 6.0f;
        constexpr float kFireworkRocketVelXMin = -0.8f;
        constexpr float kFireworkRocketVelXMax = 0.8f;
        constexpr float kFireworkRocketVelYMin = 6.2f;
        constexpr float kFireworkRocketVelYMax = 8.0f;
        constexpr float kFireworkRocketVelZMin = -0.8f;
        constexpr float kFireworkRocketVelZMax = 0.8f;
        constexpr float kFireworkRocketFuseMin = 1.0f;
        constexpr float kFireworkRocketFuseMax = 1.8f;
        constexpr float kFireworkRocketColorMin = 0.3f;
        constexpr float kFireworkRocketColorMax = 1.0f;
        constexpr glm::vec3 kFireworkRocketGravity = glm::vec3(0.0f, -3.0f, 0.0f);
        constexpr float kFireworkMegaLaunchCooldownMin = 0.22f;
        constexpr float kFireworkMegaLaunchCooldownMax = 0.48f;
        constexpr float kFireworkSalvoCooldownMin = 1.2f;
        constexpr float kFireworkSalvoCooldownMax = 2.3f;
        constexpr int kFireworkSalvoRocketsMin = 2;
        constexpr int kFireworkSalvoRocketsMax = 4;
        constexpr float kFireworkFinalePeriodMin = 14.0f;
        constexpr float kFireworkFinalePeriodMax = 22.0f;
        constexpr int kFireworkFinaleWaveCountMin = 5;
        constexpr int kFireworkFinaleWaveCountMax = 8;
        constexpr float kFireworkFinaleWaveCooldownMin = 0.24f;
        constexpr float kFireworkFinaleWaveCooldownMax = 0.45f;
        constexpr int kFireworkFinaleWaveRocketsMin = 4;
        constexpr int kFireworkFinaleWaveRocketsMax = 7;

        constexpr int kFireworkBurstBaseCount = 110;
        constexpr int kFireworkCoreFlashCount = 22;
        constexpr float kFireworkRingDirYMin = -0.1f;
        constexpr float kFireworkRingDirYMax = 0.2f;
        constexpr float kFireworkSpiralDirYMin = -0.05f;
        constexpr float kFireworkSpiralDirYMax = 0.35f;
        constexpr float kFireworkWillowDirYMin = 0.15f;
        constexpr float kFireworkWillowDirYMax = 0.65f;
        constexpr float kFireworkBurstSpeedSingleMin = 2.4f;
        constexpr float kFireworkBurstSpeedSingleMax = 5.6f;
        constexpr float kFireworkBurstSpeedSpiralMin = 3.0f;
        constexpr float kFireworkBurstSpeedSpiralMax = 6.8f;
        constexpr float kFireworkBurstSpeedWillowMin = 1.7f;
        constexpr float kFireworkBurstSpeedWillowMax = 3.2f;
        constexpr float kFireworkBurstSpeedDoubleEvenMin = 2.0f;
        constexpr float kFireworkBurstSpeedDoubleEvenMax = 3.0f;
        constexpr float kFireworkBurstSpeedDoubleOddMin = 4.0f;
        constexpr float kFireworkBurstSpeedDoubleOddMax = 6.2f;
        constexpr float kFireworkBurstLifeMin = 1.0f;
        constexpr float kFireworkBurstLifeMax = 1.9f;
        constexpr float kFireworkBurstLifeWillowMin = 1.8f;
        constexpr float kFireworkBurstLifeWillowMax = 2.9f;
        constexpr float kFireworkBurstSizeStartMin = 0.06f;
        constexpr float kFireworkBurstSizeStartMax = 0.12f;
        constexpr float kFireworkBurstSizeWillowMin = 0.08f;
        constexpr float kFireworkBurstSizeWillowMax = 0.16f;
        constexpr float kFireworkBurstSizeEnd = 0.01f;
        constexpr float kFireworkBurstEndColorScale = 0.3f;
        constexpr glm::vec3 kFireworkBurstGravity = glm::vec3(0.0f, -2.8f, 0.0f);
        constexpr float kFireworkRocketBillboardSize = 0.08f;
        constexpr float kFireworkTrailLifeMin = 0.18f;
        constexpr float kFireworkTrailLifeMax = 0.34f;
        constexpr float kFireworkTrailSizeStartMin = 0.03f;
        constexpr float kFireworkTrailSizeStartMax = 0.06f;
    }
}
