#include <iostream>
#include <runtime/particle_runtime.h>
#include "particle_runtime_internal.h"
#include <gfx/shader_utils.h>
#include <gfx/texture_utils.h>
#include <glm/gtc/type_ptr.hpp>

namespace particle_runtime
{
    ParticleUniforms ParticleUniforms::query(GLuint shaderProgram)
    {
        ParticleUniforms uniforms;
        uniforms.view = glGetUniformLocation(shaderProgram, "uView");
        uniforms.projection = glGetUniformLocation(shaderProgram, "uProjection");
        uniforms.camRight = glGetUniformLocation(shaderProgram, "uCamRight");
        uniforms.camUp = glGetUniformLocation(shaderProgram, "uCamUp");
        uniforms.useInstancing = glGetUniformLocation(shaderProgram, "uUseInstancing");
        uniforms.singlePos = glGetUniformLocation(shaderProgram, "uSinglePos");
        uniforms.singleSize = glGetUniformLocation(shaderProgram, "uSingleSize");
        uniforms.singleColor = glGetUniformLocation(shaderProgram, "uSingleColor");
        uniforms.renderMode = glGetUniformLocation(shaderProgram, "uRenderMode");
        uniforms.particleTex = glGetUniformLocation(shaderProgram, "uParticleTex");
        uniforms.time = glGetUniformLocation(shaderProgram, "uTime");
        return uniforms;
    }

    bool createParticleRenderer(ParticleRenderer &renderer, int maxInstanceCount)
    {
        const std::string vertexShaderCode = shader_utils::readTextFile("shaders/particle.vert");
        const std::string fragmentShaderCode = shader_utils::readTextFile("shaders/particle.frag");
        if (vertexShaderCode.empty() || fragmentShaderCode.empty())
        {
            std::cout << "Missing particle shaders (shaders/particle.vert, shaders/particle.frag)." << std::endl;
            return false;
        }

        renderer.shaderProgram = shader_utils::createShaderProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
        if (renderer.shaderProgram == 0)
        {
            return false;
        }

        renderer.uniforms = ParticleUniforms::query(renderer.shaderProgram);
        renderer.snowTexture = texture_utils::loadTexture2D("textures/snowflake.png");
        if (renderer.snowTexture == 0)
        {
            std::cout << "Failed to load snow texture: textures/snowflake.png" << std::endl;
            internal::deleteProgram(renderer.shaderProgram);
            return false;
        }

        const float quadVertices[] = {
            -0.5f,
            -0.5f,
            0.0f,
            0.0f,
            0.5f,
            -0.5f,
            1.0f,
            0.0f,
            -0.5f,
            0.5f,
            0.0f,
            1.0f,
            0.5f,
            0.5f,
            1.0f,
            1.0f,
        };

        glGenVertexArrays(1, &renderer.vao);
        glGenBuffers(1, &renderer.quadVbo);
        glGenBuffers(1, &renderer.instanceVbo);

        glBindVertexArray(renderer.vao);

        glBindBuffer(GL_ARRAY_BUFFER, renderer.quadVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * static_cast<GLsizei>(sizeof(float)), (void *)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * static_cast<GLsizei>(sizeof(float)), (void *)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindBuffer(GL_ARRAY_BUFFER, renderer.instanceVbo);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(maxInstanceCount * static_cast<int>(sizeof(app_runtime::ParticleGpuInstance))),
            nullptr,
            GL_DYNAMIC_DRAW);

        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(app_runtime::ParticleGpuInstance), (void *)0);
        glEnableVertexAttribArray(2);
        glVertexAttribDivisor(2, 1);

        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(app_runtime::ParticleGpuInstance), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(3);
        glVertexAttribDivisor(3, 1);

        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(app_runtime::ParticleGpuInstance), (void *)(4 * sizeof(float)));
        glEnableVertexAttribArray(4);
        glVertexAttribDivisor(4, 1);

        glBindVertexArray(0);
        return true;
    }

    void destroyParticleRenderer(ParticleRenderer &renderer)
    {
        internal::deleteVertexArray(renderer.vao);
        internal::deleteBuffer(renderer.quadVbo);
        internal::deleteBuffer(renderer.instanceVbo);
        internal::deleteProgram(renderer.shaderProgram);
        internal::deleteTexture(renderer.snowTexture);
    }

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
        app_runtime::RenderStats &renderStats)
    {
        if (instances.empty())
        {
            return;
        }

        glUseProgram(renderer.shaderProgram);
        glUniformMatrix4fv(renderer.uniforms.view, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(renderer.uniforms.projection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(renderer.uniforms.camRight, 1, glm::value_ptr(cameraRight));
        glUniform3fv(renderer.uniforms.camUp, 1, glm::value_ptr(cameraUp));
        glUniform1i(renderer.uniforms.renderMode, static_cast<int>(renderMode));
        glUniform1i(renderer.uniforms.particleTex, 0);
        glUniform1f(renderer.uniforms.time, absoluteTime);

        if (renderMode == ParticleRenderMode::Textured)
        {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, renderer.snowTexture);
        }

        glBindVertexArray(renderer.vao);
        if (useInstancing)
        {
            glUniform1i(renderer.uniforms.useInstancing, 1);
            glBindBuffer(GL_ARRAY_BUFFER, renderer.instanceVbo);
            glBufferData(
                GL_ARRAY_BUFFER,
                static_cast<GLsizeiptr>(instances.size() * sizeof(app_runtime::ParticleGpuInstance)),
                instances.data(),
                GL_DYNAMIC_DRAW);

            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(instances.size()));
            renderStats.drawCalls += 1;
            renderStats.renderedParticles += static_cast<int>(instances.size());
        }
        else
        {
            glUniform1i(renderer.uniforms.useInstancing, 0);
            for (const app_runtime::ParticleGpuInstance &instance : instances)
            {
                glUniform3fv(renderer.uniforms.singlePos, 1, glm::value_ptr(instance.position));
                glUniform1f(renderer.uniforms.singleSize, instance.size);
                glUniform4fv(renderer.uniforms.singleColor, 1, glm::value_ptr(instance.color));
                glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
                renderStats.drawCalls += 1;
                renderStats.renderedParticles += 1;
            }
        }

        glBindVertexArray(0);
    }
}
