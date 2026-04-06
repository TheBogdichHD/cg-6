#pragma once

#include <algorithm>
#include <array>
#include <vector>
#include <glm/glm.hpp>

namespace app_runtime
{
    constexpr int FPS_GRAPH_SAMPLES = 240;

    struct RenderStats
    {
        int drawCalls = 0;
        int renderedParticles = 0;
    };

    struct Particle
    {
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 origin = glm::vec3(0.0f);
        glm::vec3 pathLimit = glm::vec3(0.0f);
        glm::vec3 velocity = glm::vec3(0.0f);
        glm::vec4 startColor = glm::vec4(1.0f);
        glm::vec4 endColor = glm::vec4(1.0f, 1.0f, 1.0f, 0.0f);
        float life = 0.0f;
        float maxLife = 1.0f;
        float startSize = 0.1f;
        float endSize = 0.02f;
        bool active = false;
        bool hasPreviousPosition = false;
    };

    struct ParticleGpuInstance
    {
        glm::vec3 position = glm::vec3(0.0f);
        float size = 0.1f;
        glm::vec4 color = glm::vec4(1.0f);
    };

    struct ParticlePool
    {
        std::vector<Particle> particles;
        std::size_t cursor = 0;
    };

    enum class FireworkPattern
    {
        Sphere,
        Ring,
        DoubleBurst,
        Spiral,
        Willow
    };

    struct FireworkRocket
    {
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 velocity = glm::vec3(0.0f);
        glm::vec3 color = glm::vec3(1.0f);
        float fuse = 1.5f;
        FireworkPattern pattern = FireworkPattern::Sphere;
        bool active = false;
    };

    struct EffectToggles
    {
        bool sparkler = true;
        bool smoke = true;
        bool snow = true;
        bool clouds = true;
        bool fireworks = true;
        bool portal = true;
    };

    struct RuntimeControl
    {
        EffectToggles effects;
        bool snowInstancingEnabled = false;
        bool showGraphOverlay = true;
    };

    struct FpsSeries
    {
        std::array<float, FPS_GRAPH_SAMPLES> values{};
        int head = 0;
        int count = 0;

        void push(float value)
        {
            values[head] = value;
            head = (head + 1) % FPS_GRAPH_SAMPLES;
            count = std::min(count + 1, FPS_GRAPH_SAMPLES);
        }

        float average() const
        {
            if (count <= 0)
            {
                return 0.0f;
            }

            float sum = 0.0f;
            for (int i = 0; i < count; ++i)
            {
                const int index = (head - count + i + FPS_GRAPH_SAMPLES) % FPS_GRAPH_SAMPLES;
                sum += values[index];
            }
            return sum / static_cast<float>(count);
        }

        void reset()
        {
            values.fill(0.0f);
            head = 0;
            count = 0;
        }
    };

    struct PerformanceMonitor
    {
        FpsSeries beforeInstancing;
        FpsSeries afterInstancing;
        float lastFrameFps = 0.0f;
        double reportTimer = 0.0;
    };

    struct ParticleSystems
    {
        ParticlePool sparkler;
        ParticlePool smoke;
        std::vector<Particle> snow;
        std::vector<Particle> clouds;
        ParticlePool portal;
        ParticlePool fireworkBursts;
        std::vector<FireworkRocket> rockets;
        float smokeAccumulator = 0.0f;
        float portalAccumulator = 0.0f;
        float fireworkLaunchTimer = 0.2f;
        float fireworkSalvoTimer = 0.8f;
        float fireworkFinaleTimer = 12.0f;
        float fireworkFinaleWaveTimer = 0.0f;
        int fireworkFinaleWavesLeft = 0;
        int fireworkPatternIndex = 0;
    };

    struct HotkeyLatchState
    {
        bool key1 = false;
        bool key2 = false;
        bool key3 = false;
        bool key4 = false;
        bool key5 = false;
        bool key6 = false;
        bool keyI = false;
        bool keyG = false;
        bool keyR = false;
        bool keyH = false;
    };
}
