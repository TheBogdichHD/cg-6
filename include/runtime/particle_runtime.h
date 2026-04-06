#pragma once

#include <random>
#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <runtime/app_runtime_types.h>

namespace particle_runtime
{
    enum class ParticleRenderMode
    {
        Soft = 0,
        Textured = 1,
        Cloud = 2,
    };

    struct ParticleUniforms
    {
        GLint view = -1;
        GLint projection = -1;
        GLint camRight = -1;
        GLint camUp = -1;
        GLint useInstancing = -1;
        GLint singlePos = -1;
        GLint singleSize = -1;
        GLint singleColor = -1;
        GLint renderMode = -1;
        GLint particleTex = -1;
        GLint time = -1;

        static ParticleUniforms query(GLuint shaderProgram);
    };

    struct ParticleRenderer
    {
        GLuint shaderProgram = 0;
        ParticleUniforms uniforms;
        GLuint vao = 0;
        GLuint quadVbo = 0;
        GLuint instanceVbo = 0;
        GLuint snowTexture = 0;
    };

    struct SparklerRenderer
    {
        GLuint pointProgram = 0;
        GLuint trailProgram = 0;
        GLuint pointVao = 0;
        GLuint pointVbo = 0;
        GLuint trailVao = 0;
        GLuint trailVbo = 0;
        GLuint sparkTexture = 0;
        GLint pointView = -1;
        GLint pointProjection = -1;
        GLint pointSize = -1;
        GLint pointSparkTex = -1;
        GLint trailView = -1;
        GLint trailProjection = -1;
        int maxSparkParticles = 0;
    };

    bool createParticleRenderer(ParticleRenderer &renderer, int maxInstanceCount);
    void destroyParticleRenderer(ParticleRenderer &renderer);

    bool createSparklerRenderer(SparklerRenderer &renderer, int maxSparkParticles);
    void destroySparklerRenderer(SparklerRenderer &renderer);

    void renderSparkler(
        SparklerRenderer &renderer,
        const app_runtime::ParticleSystems &systems,
        const app_runtime::RuntimeControl &runtime,
        const glm::mat4 &projection,
        const glm::mat4 &view,
        app_runtime::RenderStats &renderStats);

    void initializeParticleSystems(app_runtime::ParticleSystems &systems, std::mt19937 &rng);

    void updateParticleSystems(
        app_runtime::ParticleSystems &systems,
        const app_runtime::RuntimeControl &runtime,
        float deltaTime,
        float absoluteTime,
        std::mt19937 &rng);

    void collectParticleInstances(
        const app_runtime::ParticleSystems &systems,
        const app_runtime::RuntimeControl &runtime,
        std::vector<app_runtime::ParticleGpuInstance> &sharedInstances,
        std::vector<app_runtime::ParticleGpuInstance> &cloudInstances,
        std::vector<app_runtime::ParticleGpuInstance> &snowInstances);

    void renderParticleInstances(
        ParticleRenderer &renderer,
        const glm::mat4 &projection,
        const glm::mat4 &view,
        const glm::vec3 &cameraRight,
        const glm::vec3 &cameraUp,
        const std::vector<app_runtime::ParticleGpuInstance> &instances,
        bool useInstancing,
        ParticleRenderMode renderMode,
        float absoluteTime,
        app_runtime::RenderStats &renderStats);
}
