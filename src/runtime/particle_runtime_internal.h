#pragma once

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <runtime/app_runtime_types.h>
#include <runtime/particle_config.h>

namespace particle_runtime::internal
{
    inline void deleteVertexArray(GLuint &id)
    {
        if (id != 0)
        {
            glDeleteVertexArrays(1, &id);
            id = 0;
        }
    }

    inline void deleteBuffer(GLuint &id)
    {
        if (id != 0)
        {
            glDeleteBuffers(1, &id);
            id = 0;
        }
    }

    inline void deleteTexture(GLuint &id)
    {
        if (id != 0)
        {
            glDeleteTextures(1, &id);
            id = 0;
        }
    }

    inline void deleteProgram(GLuint &id)
    {
        if (id != 0)
        {
            glDeleteProgram(id);
            id = 0;
        }
    }

    struct SparkPointVertex
    {
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec4 color = glm::vec4(1.0f);
    };

    struct SparkTrailVertex
    {
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec4 color = glm::vec4(1.0f);
    };

    struct SparkPointUniforms
    {
        GLint view = -1;
        GLint projection = -1;
        GLint pointSize = -1;
        GLint sparkTex = -1;
    };

    struct SparkTrailUniforms
    {
        GLint view = -1;
        GLint projection = -1;
    };

    SparkPointUniforms querySparkPointUniforms(GLuint shaderProgram);
    SparkTrailUniforms querySparkTrailUniforms(GLuint shaderProgram);

    float randomRange(std::mt19937 &rng, float minValue, float maxValue);
    int randomIntRange(std::mt19937 &rng, int minValue, int maxValue);
    glm::vec3 randomDirection(std::mt19937 &rng);

    template <typename SpawnFn>
    void emitByRate(float &accumulator, float rate, float deltaTime, SpawnFn spawn)
    {
        accumulator += rate * deltaTime;
        while (accumulator >= 1.0f)
        {
            spawn();
            accumulator -= 1.0f;
        }
    }

    template <typename UpdateFn>
    void updateActiveParticles(std::vector<app_runtime::Particle> &particles, UpdateFn update)
    {
        for (app_runtime::Particle &particle : particles)
        {
            if (particle.active)
            {
                update(particle);
            }
        }
    }

    template <typename UpdateFn>
    void updateActiveParticles(app_runtime::ParticlePool &pool, UpdateFn update)
    {
        updateActiveParticles(pool.particles, update);
    }

    app_runtime::Particle &acquireParticle(app_runtime::ParticlePool &pool);

    void respawnSnowParticle(app_runtime::Particle &particle, std::mt19937 &rng);
    void respawnCloudParticle(app_runtime::Particle &particle, std::mt19937 &rng);

    void updateParticleCommon(app_runtime::Particle &particle, float deltaTime, const glm::vec3 &acceleration);

    glm::vec4 evaluateParticleColor(const app_runtime::Particle &particle);
    float evaluateParticleSize(const app_runtime::Particle &particle);

    void appendActiveParticles(const std::vector<app_runtime::Particle> &particles, std::vector<app_runtime::ParticleGpuInstance> &instances);

    inline void appendActiveParticles(const app_runtime::ParticlePool &pool, std::vector<app_runtime::ParticleGpuInstance> &instances)
    {
        appendActiveParticles(pool.particles, instances);
    }

    float computeStaggerOffset(float maxValue, float deltaPerMs);
    void initSparklerParticle(app_runtime::Particle &particle, std::mt19937 &rng);

    void spawnSmokeParticle(app_runtime::ParticleSystems &systems, std::mt19937 &rng);
    void spawnPortalParticle(app_runtime::ParticleSystems &systems, std::mt19937 &rng);
    void spawnFireworkRocket(app_runtime::ParticleSystems &systems, std::mt19937 &rng);
    void spawnFireworkTrailParticle(app_runtime::ParticleSystems &systems, const app_runtime::FireworkRocket &rocket, std::mt19937 &rng);
    void spawnFireworkBurstParticles(app_runtime::ParticleSystems &systems, const app_runtime::FireworkRocket &rocket, std::mt19937 &rng);
}
