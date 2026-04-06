#include "particle_runtime_internal.h"
#include <glm/gtc/constants.hpp>

namespace particle_runtime::internal
{
    namespace
    {
        constexpr std::array<glm::vec3, 8> kFireworkPalette = {
            glm::vec3(1.0f, 0.34f, 0.22f),
            glm::vec3(1.0f, 0.72f, 0.22f),
            glm::vec3(0.24f, 0.88f, 1.0f),
            glm::vec3(0.43f, 1.0f, 0.56f),
            glm::vec3(1.0f, 0.28f, 0.78f),
            glm::vec3(0.83f, 0.72f, 1.0f),
            glm::vec3(1.0f, 0.95f, 0.48f),
            glm::vec3(0.98f, 0.56f, 0.16f),
        };

        glm::vec3 pickFireworkColor(std::mt19937 &rng)
        {
            const int idx = static_cast<int>(randomRange(rng, 0.0f, static_cast<float>(kFireworkPalette.size() - 0.001f)));
            const glm::vec3 base = kFireworkPalette[std::clamp(idx, 0, static_cast<int>(kFireworkPalette.size() - 1))];
            return glm::clamp(base * randomRange(rng, 0.9f, 1.08f), 0.0f, 1.0f);
        }
    }

    SparkPointUniforms querySparkPointUniforms(GLuint shaderProgram)
    {
        SparkPointUniforms uniforms;
        uniforms.view = glGetUniformLocation(shaderProgram, "uView");
        uniforms.projection = glGetUniformLocation(shaderProgram, "uProjection");
        uniforms.pointSize = glGetUniformLocation(shaderProgram, "uPointSize");
        uniforms.sparkTex = glGetUniformLocation(shaderProgram, "uSparkTex");
        return uniforms;
    }

    SparkTrailUniforms querySparkTrailUniforms(GLuint shaderProgram)
    {
        SparkTrailUniforms uniforms;
        uniforms.view = glGetUniformLocation(shaderProgram, "uView");
        uniforms.projection = glGetUniformLocation(shaderProgram, "uProjection");
        return uniforms;
    }

    float randomRange(std::mt19937 &rng, float minValue, float maxValue)
    {
        std::uniform_real_distribution<float> distribution(minValue, maxValue);
        return distribution(rng);
    }

    int randomIntRange(std::mt19937 &rng, int minValue, int maxValue)
    {
        std::uniform_int_distribution<int> distribution(minValue, maxValue);
        return distribution(rng);
    }

    glm::vec3 randomDirection(std::mt19937 &rng)
    {
        const float z = randomRange(rng, -1.0f, 1.0f);
        const float angle = randomRange(rng, 0.0f, glm::two_pi<float>());
        const float radius = std::sqrt(std::max(0.0f, 1.0f - z * z));
        return glm::normalize(glm::vec3(radius * std::cos(angle), z, radius * std::sin(angle)));
    }

    app_runtime::Particle &acquireParticle(app_runtime::ParticlePool &pool)
    {
        const std::size_t particleCount = pool.particles.size();
        for (std::size_t i = 0; i < particleCount; ++i)
        {
            const std::size_t index = (pool.cursor + i) % particleCount;
            if (!pool.particles[index].active)
            {
                pool.cursor = (index + 1) % particleCount;
                return pool.particles[index];
            }
        }

        pool.cursor = (pool.cursor + 1) % particleCount;
        return pool.particles[pool.cursor];
    }

    void respawnSnowParticle(app_runtime::Particle &particle, std::mt19937 &rng)
    {
        particle.active = true;
        particle.position = glm::vec3(
            randomRange(rng, config::kSnowSpawnXMin, config::kSnowSpawnXMax),
            randomRange(rng, config::kSnowSpawnYMin, config::kSnowSpawnYMax),
            randomRange(rng, config::kSnowSpawnZMin, config::kSnowSpawnZMax));
        particle.velocity = glm::vec3(
            randomRange(rng, config::kSnowVelXMin, config::kSnowVelXMax),
            randomRange(rng, config::kSnowVelYMin, config::kSnowVelYMax),
            randomRange(rng, config::kSnowVelZMin, config::kSnowVelZMax));
        particle.life = randomRange(rng, config::kSnowLifeMin, config::kSnowLifeMax);
        particle.maxLife = particle.life;
        particle.startSize = randomRange(rng, config::kSnowSizeMin, config::kSnowSizeMax);
        particle.endSize = particle.startSize;
        particle.startColor = glm::vec4(0.92f, 0.95f, 1.0f, randomRange(rng, config::kSnowAlphaMin, config::kSnowAlphaMax));
        particle.endColor = particle.startColor;
    }

    void respawnCloudParticle(app_runtime::Particle &particle, std::mt19937 &rng)
    {
        const int layer = randomIntRange(rng, 0, 2);
        float yMin = config::kCloudBand2YMin;
        float yMax = config::kCloudBand2YMax;
        float layerSpeedScale = 1.0f;
        if (layer == 0)
        {
            yMin = config::kCloudBand1YMin;
            yMax = config::kCloudBand1YMax;
            layerSpeedScale = 0.86f;
        }
        else if (layer == 2)
        {
            yMin = config::kCloudBand3YMin;
            yMax = config::kCloudBand3YMax;
            layerSpeedScale = 1.22f;
        }

        const float x = randomRange(rng, config::kCloudSpawnXMin, config::kCloudSpawnXMax);
        const float z = randomRange(rng, config::kCloudSpawnZMin, config::kCloudSpawnZMax);
        const float y = randomRange(rng, yMin, yMax);
        const float driftPhase = std::sin(x * 0.11f + z * 0.07f);

        particle.active = true;
        particle.position = glm::vec3(x, y, z);

        const glm::vec3 windBase = glm::vec3(
            config::kCloudWindBaseX,
            randomRange(rng, config::kCloudUpdraftMin, config::kCloudUpdraftMax),
            config::kCloudWindBaseZ + driftPhase * 0.012f);
        const glm::vec3 windJitter = glm::vec3(
            randomRange(rng, -config::kCloudWindJitterX, config::kCloudWindJitterX),
            randomRange(rng, -0.003f, 0.003f),
            randomRange(rng, -config::kCloudWindJitterZ, config::kCloudWindJitterZ));
        particle.velocity = (windBase + windJitter) * layerSpeedScale;

        particle.life = randomRange(rng, config::kCloudLifeMin, config::kCloudLifeMax) * (1.0f + 0.05f * static_cast<float>(layer));
        particle.maxLife = particle.life;
        particle.startSize = randomRange(rng, config::kCloudSizeStartMin, config::kCloudSizeStartMax) * (1.0f + 0.12f * static_cast<float>(layer));
        particle.endSize = particle.startSize * randomRange(rng, config::kCloudSizeEndScaleMin, config::kCloudSizeEndScaleMax);

        const float tint = randomRange(rng, 0.0f, 1.0f);
        const glm::vec3 cloudColor = glm::mix(config::kCloudColorCool, config::kCloudColorWarm, tint);
        const float alpha = randomRange(rng, config::kCloudAlphaMin, config::kCloudAlphaMax) * (1.0f - 0.06f * static_cast<float>(layer));
        particle.startColor = glm::vec4(cloudColor, alpha);
        particle.endColor = glm::vec4(cloudColor * 0.95f, 0.0f);
    }

    void updateParticleCommon(app_runtime::Particle &particle, float deltaTime, const glm::vec3 &acceleration)
    {
        particle.velocity += acceleration * deltaTime;
        particle.position += particle.velocity * deltaTime;
        particle.life -= deltaTime;
        if (particle.life <= 0.0f)
        {
            particle.active = false;
        }
    }

    glm::vec4 evaluateParticleColor(const app_runtime::Particle &particle)
    {
        const float lifeRatio = 1.0f - std::clamp(particle.life / std::max(0.001f, particle.maxLife), 0.0f, 1.0f);
        return glm::mix(particle.startColor, particle.endColor, lifeRatio);
    }

    float evaluateParticleSize(const app_runtime::Particle &particle)
    {
        const float lifeRatio = 1.0f - std::clamp(particle.life / std::max(0.001f, particle.maxLife), 0.0f, 1.0f);
        return glm::mix(particle.startSize, particle.endSize, lifeRatio);
    }

    void appendActiveParticles(const std::vector<app_runtime::Particle> &particles, std::vector<app_runtime::ParticleGpuInstance> &instances)
    {
        for (const app_runtime::Particle &particle : particles)
        {
            if (!particle.active)
            {
                continue;
            }

            app_runtime::ParticleGpuInstance instance;
            instance.position = particle.position;
            instance.size = evaluateParticleSize(particle);
            instance.color = evaluateParticleColor(particle);
            instances.push_back(instance);
        }
    }

    float computeStaggerOffset(float maxValue, float deltaPerMs)
    {
        const float maxAbs = std::abs(maxValue);
        if (maxAbs < 0.0001f)
        {
            return 0.0f;
        }

        const float magnitude = std::fmod(std::abs(deltaPerMs) * 1000.0f, maxAbs);
        return maxValue >= 0.0f ? magnitude : -magnitude;
    }

    void initSparklerParticle(app_runtime::Particle &particle, std::mt19937 &rng)
    {
        const float radius = randomRange(rng, config::kSparklerPathRadiusMin, config::kSparklerPathRadiusMax);
        const glm::vec3 direction = randomDirection(rng);
        const glm::vec3 pathMax = direction * radius;

        const float multiplier = randomRange(rng, config::kSparklerMultiplierMin, config::kSparklerMultiplierMax);
        const glm::vec3 deltaPerMs = pathMax / std::max(1.0f, multiplier);
        const glm::vec3 velocityPerSecond = deltaPerMs * 1000.0f;

        particle.active = true;
        particle.origin = glm::vec3(0.0f, config::kSparklerSpawnY, 0.0f);
        particle.pathLimit = pathMax;
        particle.velocity = velocityPerSecond;

        const glm::vec3 initialOffset = glm::vec3(
            computeStaggerOffset(pathMax.x, deltaPerMs.x),
            computeStaggerOffset(pathMax.y, deltaPerMs.y),
            computeStaggerOffset(pathMax.z, deltaPerMs.z));
        particle.position = particle.origin + initialOffset;
        particle.hasPreviousPosition = false;

        particle.maxLife = multiplier / 1000.0f;
        particle.life = particle.maxLife;
        particle.startSize = randomRange(rng, config::kSparklerSizeStartMin, config::kSparklerSizeStartMax);
        particle.endSize = config::kSparklerSizeEnd;
        particle.startColor = glm::vec4(1.0f, randomRange(rng, config::kSparklerColorStartGMin, config::kSparklerColorStartGMax), 0.28f, 1.0f);
        particle.endColor = config::kSparklerColorEnd;
    }

    void spawnSmokeParticle(app_runtime::ParticleSystems &systems, std::mt19937 &rng)
    {
        app_runtime::Particle &particle = acquireParticle(systems.smoke);
        particle.active = true;
        particle.position = glm::vec3(
            config::kSmokeCenterX + randomRange(rng, config::kSmokeSpawnXZMin, config::kSmokeSpawnXZMax),
            config::kSmokeSpawnY,
            config::kSmokeCenterZ + randomRange(rng, config::kSmokeSpawnXZMin, config::kSmokeSpawnXZMax));
        particle.velocity = glm::vec3(
            randomRange(rng, config::kSmokeVelXMin, config::kSmokeVelXMax),
            randomRange(rng, config::kSmokeVelYMin, config::kSmokeVelYMax),
            randomRange(rng, config::kSmokeVelZMin, config::kSmokeVelZMax));
        particle.maxLife = randomRange(rng, config::kSmokeLifeMin, config::kSmokeLifeMax);
        particle.life = particle.maxLife;
        particle.startSize = randomRange(rng, config::kSmokeSizeStartMin, config::kSmokeSizeStartMax);
        particle.endSize = randomRange(rng, config::kSmokeSizeEndMin, config::kSmokeSizeEndMax);
        particle.startColor = config::kSmokeColorStart;
        particle.endColor = config::kSmokeColorEnd;
    }

    void spawnPortalParticle(app_runtime::ParticleSystems &systems, std::mt19937 &rng)
    {
        app_runtime::Particle &particle = acquireParticle(systems.portal);
        const float angle = randomRange(rng, 0.0f, glm::two_pi<float>());
        const float radius = randomRange(rng, config::kPortalRadiusMin, config::kPortalRadiusMax);
        particle.active = true;
        particle.position = glm::vec3(
            std::cos(angle) * radius + config::kPortalCenter.x,
            config::kPortalCenter.y + randomRange(rng, config::kPortalSpawnYOffsetMin, config::kPortalSpawnYOffsetMax),
            std::sin(angle) * radius + config::kPortalCenter.z);
        particle.velocity = glm::vec3(-std::sin(angle), randomRange(rng, config::kPortalVelYMin, config::kPortalVelYMax), std::cos(angle)) * randomRange(rng, config::kPortalSpeedMin, config::kPortalSpeedMax);
        particle.maxLife = randomRange(rng, config::kPortalLifeMin, config::kPortalLifeMax);
        particle.life = particle.maxLife;
        particle.startSize = randomRange(rng, config::kPortalSizeStartMin, config::kPortalSizeStartMax);
        particle.endSize = randomRange(rng, config::kPortalSizeEndMin, config::kPortalSizeEndMax);
        particle.startColor = config::kPortalColorStart;
        particle.endColor = config::kPortalColorEnd;
    }

    void spawnFireworkRocket(app_runtime::ParticleSystems &systems, std::mt19937 &rng)
    {
        for (app_runtime::FireworkRocket &rocket : systems.rockets)
        {
            if (rocket.active)
            {
                continue;
            }

            rocket.active = true;
            rocket.position = glm::vec3(
                randomRange(rng, config::kFireworkRocketSpawnXMin, config::kFireworkRocketSpawnXMax),
                config::kFireworkRocketSpawnY,
                randomRange(rng, config::kFireworkRocketSpawnZMin, config::kFireworkRocketSpawnZMax));
            rocket.velocity = glm::vec3(
                randomRange(rng, config::kFireworkRocketVelXMin, config::kFireworkRocketVelXMax),
                randomRange(rng, config::kFireworkRocketVelYMin, config::kFireworkRocketVelYMax),
                randomRange(rng, config::kFireworkRocketVelZMin, config::kFireworkRocketVelZMax));
            rocket.fuse = randomRange(rng, config::kFireworkRocketFuseMin, config::kFireworkRocketFuseMax);
            rocket.pattern = static_cast<app_runtime::FireworkPattern>(systems.fireworkPatternIndex % 5);
            systems.fireworkPatternIndex += 1;
            rocket.color = pickFireworkColor(rng);
            return;
        }
    }

    void spawnFireworkTrailParticle(app_runtime::ParticleSystems &systems, const app_runtime::FireworkRocket &rocket, std::mt19937 &rng)
    {
        app_runtime::Particle &particle = acquireParticle(systems.fireworkBursts);
        particle.active = true;
        particle.position = rocket.position;
        particle.velocity = glm::vec3(
            randomRange(rng, -0.35f, 0.35f),
            randomRange(rng, -0.15f, 0.15f),
            randomRange(rng, -0.35f, 0.35f));
        particle.maxLife = randomRange(rng, config::kFireworkTrailLifeMin, config::kFireworkTrailLifeMax);
        particle.life = particle.maxLife;
        particle.startSize = randomRange(rng, config::kFireworkTrailSizeStartMin, config::kFireworkTrailSizeStartMax);
        particle.endSize = config::kFireworkBurstSizeEnd;
        particle.startColor = glm::vec4(glm::mix(rocket.color, glm::vec3(1.0f, 0.72f, 0.25f), 0.55f), 0.72f);
        particle.endColor = glm::vec4(0.18f, 0.12f, 0.08f, 0.0f);
    }

    void spawnFireworkBurstParticles(app_runtime::ParticleSystems &systems, const app_runtime::FireworkRocket &rocket, std::mt19937 &rng)
    {
        const int baseCount = config::kFireworkBurstBaseCount;
        const int particleCount = rocket.pattern == app_runtime::FireworkPattern::DoubleBurst ? baseCount * 2 : baseCount;

        for (int i = 0; i < particleCount; ++i)
        {
            app_runtime::Particle &particle = acquireParticle(systems.fireworkBursts);
            particle.active = true;
            particle.position = rocket.position;

            glm::vec3 direction;
            if (rocket.pattern == app_runtime::FireworkPattern::Ring)
            {
                const float angle = randomRange(rng, 0.0f, glm::two_pi<float>());
                direction = glm::normalize(glm::vec3(std::cos(angle), randomRange(rng, config::kFireworkRingDirYMin, config::kFireworkRingDirYMax), std::sin(angle)));
            }
            else if (rocket.pattern == app_runtime::FireworkPattern::Spiral)
            {
                const float t = static_cast<float>(i) / std::max(1, particleCount - 1);
                const float angle = t * glm::two_pi<float>() * randomRange(rng, 2.2f, 4.5f);
                const float y = glm::mix(config::kFireworkSpiralDirYMin, config::kFireworkSpiralDirYMax, t);
                direction = glm::normalize(glm::vec3(std::cos(angle), y, std::sin(angle)));
            }
            else if (rocket.pattern == app_runtime::FireworkPattern::Willow)
            {
                const float angle = randomRange(rng, 0.0f, glm::two_pi<float>());
                const float radial = randomRange(rng, 0.2f, 0.8f);
                direction = glm::normalize(glm::vec3(std::cos(angle) * radial, randomRange(rng, config::kFireworkWillowDirYMin, config::kFireworkWillowDirYMax), std::sin(angle) * radial));
            }
            else
            {
                direction = randomDirection(rng);
            }

            float speed = randomRange(rng, config::kFireworkBurstSpeedSingleMin, config::kFireworkBurstSpeedSingleMax);
            if (rocket.pattern == app_runtime::FireworkPattern::DoubleBurst)
            {
                speed = randomRange(
                    rng,
                    (i % 2 == 0) ? config::kFireworkBurstSpeedDoubleEvenMin : config::kFireworkBurstSpeedDoubleOddMin,
                    (i % 2 == 0) ? config::kFireworkBurstSpeedDoubleEvenMax : config::kFireworkBurstSpeedDoubleOddMax);
            }
            else if (rocket.pattern == app_runtime::FireworkPattern::Spiral)
            {
                speed = randomRange(rng, config::kFireworkBurstSpeedSpiralMin, config::kFireworkBurstSpeedSpiralMax);
            }
            else if (rocket.pattern == app_runtime::FireworkPattern::Willow)
            {
                speed = randomRange(rng, config::kFireworkBurstSpeedWillowMin, config::kFireworkBurstSpeedWillowMax);
            }

            particle.velocity = direction * speed;
            particle.maxLife = rocket.pattern == app_runtime::FireworkPattern::Willow
                                   ? randomRange(rng, config::kFireworkBurstLifeWillowMin, config::kFireworkBurstLifeWillowMax)
                                   : randomRange(rng, config::kFireworkBurstLifeMin, config::kFireworkBurstLifeMax);
            particle.life = particle.maxLife;
            particle.startSize = rocket.pattern == app_runtime::FireworkPattern::Willow
                                     ? randomRange(rng, config::kFireworkBurstSizeWillowMin, config::kFireworkBurstSizeWillowMax)
                                     : randomRange(rng, config::kFireworkBurstSizeStartMin, config::kFireworkBurstSizeStartMax);
            particle.endSize = config::kFireworkBurstSizeEnd;

            const glm::vec3 warmCore = glm::mix(rocket.color, glm::vec3(1.0f, 0.95f, 0.75f), randomRange(rng, 0.15f, 0.45f));
            const float alpha = rocket.pattern == app_runtime::FireworkPattern::Willow ? 0.82f : 1.0f;
            particle.startColor = glm::vec4(warmCore, alpha);
            particle.endColor = rocket.pattern == app_runtime::FireworkPattern::Willow
                                    ? glm::vec4(0.95f, 0.62f, 0.2f, 0.0f)
                                    : glm::vec4(rocket.color * config::kFireworkBurstEndColorScale, 0.0f);
        }

        for (int i = 0; i < config::kFireworkCoreFlashCount; ++i)
        {
            app_runtime::Particle &particle = acquireParticle(systems.fireworkBursts);
            particle.active = true;
            particle.position = rocket.position;
            particle.velocity = randomDirection(rng) * randomRange(rng, 0.6f, 1.9f);
            particle.maxLife = randomRange(rng, 0.18f, 0.42f);
            particle.life = particle.maxLife;
            particle.startSize = randomRange(rng, 0.08f, 0.16f);
            particle.endSize = 0.01f;
            particle.startColor = glm::vec4(1.0f, 0.95f, 0.78f, 0.95f);
            particle.endColor = glm::vec4(1.0f, 0.45f, 0.12f, 0.0f);
        }
    }
}
