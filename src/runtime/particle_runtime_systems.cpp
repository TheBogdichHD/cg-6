#include <runtime/particle_runtime.h>
#include "particle_runtime_internal.h"

namespace particle_runtime
{
    void initializeParticleSystems(app_runtime::ParticleSystems &systems, std::mt19937 &rng)
    {
        systems.sparkler.particles.resize(config::kSparklerPoolSize);
        systems.smoke.particles.resize(config::kSmokePoolSize);
        systems.portal.particles.resize(config::kPortalPoolSize);
        systems.fireworkBursts.particles.resize(config::kFireworkBurstPoolSize);
        systems.snow.resize(config::kSnowPoolSize);
        systems.clouds.resize(config::kCloudPoolSize);
        systems.rockets.resize(config::kFireworkRocketPoolSize);

        for (app_runtime::Particle &particle : systems.sparkler.particles)
        {
            internal::initSparklerParticle(particle, rng);
        }

        for (app_runtime::Particle &particle : systems.snow)
        {
            internal::respawnSnowParticle(particle, rng);
        }

        for (app_runtime::Particle &particle : systems.clouds)
        {
            internal::respawnCloudParticle(particle, rng);
        }
    }

    void updateParticleSystems(
        app_runtime::ParticleSystems &systems,
        const app_runtime::RuntimeControl &runtime,
        float deltaTime,
        float absoluteTime,
        std::mt19937 &rng)
    {
        if (runtime.effects.smoke)
        {
            internal::emitByRate(systems.smokeAccumulator, config::kSmokeEmitRate, deltaTime, [&]()
                                 { internal::spawnSmokeParticle(systems, rng); });
        }

        if (runtime.effects.portal)
        {
            internal::emitByRate(systems.portalAccumulator, config::kPortalEmitRate, deltaTime, [&]()
                                 { internal::spawnPortalParticle(systems, rng); });
        }

        if (runtime.effects.fireworks)
        {
            systems.fireworkLaunchTimer -= deltaTime;
            if (systems.fireworkLaunchTimer <= 0.0f)
            {
                internal::spawnFireworkRocket(systems, rng);
                systems.fireworkLaunchTimer = internal::randomRange(rng, config::kFireworkMegaLaunchCooldownMin, config::kFireworkMegaLaunchCooldownMax);
            }

            systems.fireworkSalvoTimer -= deltaTime;
            if (systems.fireworkSalvoTimer <= 0.0f)
            {
                const int salvoRockets = internal::randomIntRange(
                    rng,
                    config::kFireworkSalvoRocketsMin,
                    config::kFireworkSalvoRocketsMax);
                for (int i = 0; i < salvoRockets; ++i)
                {
                    internal::spawnFireworkRocket(systems, rng);
                }
                systems.fireworkSalvoTimer = internal::randomRange(rng, config::kFireworkSalvoCooldownMin, config::kFireworkSalvoCooldownMax);
            }

            systems.fireworkFinaleTimer -= deltaTime;
            if (systems.fireworkFinaleTimer <= 0.0f && systems.fireworkFinaleWavesLeft <= 0)
            {
                systems.fireworkFinaleWavesLeft = internal::randomIntRange(
                    rng,
                    config::kFireworkFinaleWaveCountMin,
                    config::kFireworkFinaleWaveCountMax);
                systems.fireworkFinaleWaveTimer = 0.0f;
                systems.fireworkFinaleTimer = internal::randomRange(rng, config::kFireworkFinalePeriodMin, config::kFireworkFinalePeriodMax);
            }

            if (systems.fireworkFinaleWavesLeft > 0)
            {
                systems.fireworkFinaleWaveTimer -= deltaTime;
                if (systems.fireworkFinaleWaveTimer <= 0.0f)
                {
                    const int waveRockets = internal::randomIntRange(
                        rng,
                        config::kFireworkFinaleWaveRocketsMin,
                        config::kFireworkFinaleWaveRocketsMax);
                    for (int i = 0; i < waveRockets; ++i)
                    {
                        internal::spawnFireworkRocket(systems, rng);
                    }

                    systems.fireworkFinaleWavesLeft -= 1;
                    systems.fireworkFinaleWaveTimer = internal::randomRange(
                        rng,
                        config::kFireworkFinaleWaveCooldownMin,
                        config::kFireworkFinaleWaveCooldownMax);
                }
            }
        }

        internal::updateActiveParticles(systems.sparkler, [&](app_runtime::Particle &particle)
                                        {
            particle.hasPreviousPosition = true;

            particle.position += particle.velocity * deltaTime;
            particle.life -= deltaTime;

            const glm::vec3 local = particle.position - particle.origin;
            if (glm::length(local) > glm::length(particle.pathLimit) ||
                particle.life <= 0.0f)
            {
                internal::initSparklerParticle(particle, rng);
            } });

        internal::updateActiveParticles(systems.smoke, [&](app_runtime::Particle &particle)
                                        {
            const glm::vec3 drag = -particle.velocity * config::kSmokeDragFactor;
            internal::updateParticleCommon(particle, deltaTime, config::kSmokeBuoyancy + drag); });

        internal::updateActiveParticles(systems.portal, [&](app_runtime::Particle &particle)
                                        {
            const glm::vec3 toCenter = config::kPortalCenter - particle.position;
            const glm::vec3 swirl = glm::cross(glm::normalize(glm::vec3(toCenter.x, 0.0f, toCenter.z) + glm::vec3(0.0001f)), glm::vec3(0.0f, 1.0f, 0.0f));
            internal::updateParticleCommon(particle, deltaTime, swirl * config::kPortalSwirlStrength + toCenter * config::kPortalPullStrength); });

        internal::updateActiveParticles(systems.fireworkBursts, [&](app_runtime::Particle &particle)
                                        { internal::updateParticleCommon(particle, deltaTime, config::kFireworkBurstGravity); });

        for (app_runtime::FireworkRocket &rocket : systems.rockets)
        {
            if (!rocket.active)
            {
                continue;
            }

            internal::spawnFireworkTrailParticle(systems, rocket, rng);

            rocket.velocity += config::kFireworkRocketGravity * deltaTime;
            rocket.position += rocket.velocity * deltaTime;
            rocket.fuse -= deltaTime;
            if (rocket.fuse <= 0.0f)
            {
                internal::spawnFireworkBurstParticles(systems, rocket, rng);
                rocket.active = false;
            }
        }

        for (app_runtime::Particle &particle : systems.snow)
        {
            particle.position += particle.velocity * deltaTime;
            particle.position.x += std::sin(absoluteTime * config::kSnowSwayFrequency + particle.position.z) * config::kSnowSwayAmplitude * deltaTime;
            particle.life -= deltaTime;
            if (particle.position.y < config::kSnowRecycleYThreshold || particle.life <= 0.0f)
            {
                internal::respawnSnowParticle(particle, rng);
            }
        }

        for (app_runtime::Particle &particle : systems.clouds)
        {
            particle.position += particle.velocity * deltaTime;
            particle.life -= deltaTime;
            if (particle.life <= 0.0f)
            {
                internal::respawnCloudParticle(particle, rng);
            }
        }
    }

    void collectParticleInstances(
        const app_runtime::ParticleSystems &systems,
        const app_runtime::RuntimeControl &runtime,
        std::vector<app_runtime::ParticleGpuInstance> &sharedInstances,
        std::vector<app_runtime::ParticleGpuInstance> &cloudInstances,
        std::vector<app_runtime::ParticleGpuInstance> &snowInstances)
    {
        sharedInstances.clear();
        cloudInstances.clear();
        snowInstances.clear();

        if (runtime.effects.smoke)
        {
            internal::appendActiveParticles(systems.smoke, sharedInstances);
        }
        if (runtime.effects.clouds)
        {
            internal::appendActiveParticles(systems.clouds, cloudInstances);
        }
        if (runtime.effects.portal)
        {
            internal::appendActiveParticles(systems.portal, sharedInstances);
        }
        if (runtime.effects.fireworks)
        {
            internal::appendActiveParticles(systems.fireworkBursts, sharedInstances);
            for (const app_runtime::FireworkRocket &rocket : systems.rockets)
            {
                if (!rocket.active)
                {
                    continue;
                }

                app_runtime::ParticleGpuInstance instance;
                instance.position = rocket.position;
                instance.size = config::kFireworkRocketBillboardSize;
                instance.color = glm::vec4(rocket.color, 1.0f);
                sharedInstances.push_back(instance);
            }
        }
        if (runtime.effects.snow)
        {
            internal::appendActiveParticles(systems.snow, snowInstances);
        }
    }
}
