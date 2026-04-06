#include <iostream>
#include <vector>
#include <runtime/particle_runtime.h>
#include "particle_runtime_internal.h"
#include <gfx/shader_utils.h>
#include <gfx/texture_utils.h>
#include <glm/gtc/type_ptr.hpp>

namespace particle_runtime
{
    bool createSparklerRenderer(SparklerRenderer &renderer, int maxSparkParticles)
    {
        const std::string sparkPointVertexCode = shader_utils::readTextFile("shaders/spark_point.vert");
        const std::string sparkPointFragmentCode = shader_utils::readTextFile("shaders/spark_point.frag");
        const std::string sparkTrailVertexCode = shader_utils::readTextFile("shaders/spark_trail.vert");
        const std::string sparkTrailFragmentCode = shader_utils::readTextFile("shaders/spark_trail.frag");

        if (sparkPointVertexCode.empty() || sparkPointFragmentCode.empty() || sparkTrailVertexCode.empty() || sparkTrailFragmentCode.empty())
        {
            std::cout << "Missing sparkler shaders (shaders/spark_point.*, shaders/spark_trail.*)." << std::endl;
            return false;
        }

        renderer.pointProgram = shader_utils::createShaderProgram(sparkPointVertexCode.c_str(), sparkPointFragmentCode.c_str());
        renderer.trailProgram = shader_utils::createShaderProgram(sparkTrailVertexCode.c_str(), sparkTrailFragmentCode.c_str());
        if (renderer.pointProgram == 0 || renderer.trailProgram == 0)
        {
            internal::deleteProgram(renderer.pointProgram);
            internal::deleteProgram(renderer.trailProgram);
            return false;
        }

        renderer.maxSparkParticles = maxSparkParticles;
        const internal::SparkPointUniforms pointUniforms = internal::querySparkPointUniforms(renderer.pointProgram);
        const internal::SparkTrailUniforms trailUniforms = internal::querySparkTrailUniforms(renderer.trailProgram);
        renderer.pointView = pointUniforms.view;
        renderer.pointProjection = pointUniforms.projection;
        renderer.pointSize = pointUniforms.pointSize;
        renderer.pointSparkTex = pointUniforms.sparkTex;
        renderer.trailView = trailUniforms.view;
        renderer.trailProjection = trailUniforms.projection;

        renderer.sparkTexture = texture_utils::loadTexture2D("textures/bengal_light.png");
        if (renderer.sparkTexture == 0)
        {
            std::cout << "Failed to load spark texture: textures/bengal_light.png" << std::endl;
            internal::deleteProgram(renderer.pointProgram);
            internal::deleteProgram(renderer.trailProgram);
            return false;
        }

        glGenVertexArrays(1, &renderer.pointVao);
        glGenBuffers(1, &renderer.pointVbo);
        glBindVertexArray(renderer.pointVao);
        glBindBuffer(GL_ARRAY_BUFFER, renderer.pointVbo);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(maxSparkParticles * static_cast<int>(sizeof(internal::SparkPointVertex))),
            nullptr,
            GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(internal::SparkPointVertex), (void *)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(internal::SparkPointVertex), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glGenVertexArrays(1, &renderer.trailVao);
        glGenBuffers(1, &renderer.trailVbo);
        glBindVertexArray(renderer.trailVao);
        glBindBuffer(GL_ARRAY_BUFFER, renderer.trailVbo);
        glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<GLsizeiptr>(maxSparkParticles * 2 * static_cast<int>(sizeof(internal::SparkTrailVertex))),
            nullptr,
            GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(internal::SparkTrailVertex), (void *)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(internal::SparkTrailVertex), (void *)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
        return true;
    }

    void destroySparklerRenderer(SparklerRenderer &renderer)
    {
        internal::deleteVertexArray(renderer.pointVao);
        internal::deleteBuffer(renderer.pointVbo);
        internal::deleteVertexArray(renderer.trailVao);
        internal::deleteBuffer(renderer.trailVbo);
        internal::deleteTexture(renderer.sparkTexture);
        internal::deleteProgram(renderer.pointProgram);
        internal::deleteProgram(renderer.trailProgram);
    }

    void renderSparkler(
        SparklerRenderer &renderer,
        const app_runtime::ParticleSystems &systems,
        const app_runtime::RuntimeControl &runtime,
        const glm::mat4 &projection,
        const glm::mat4 &view,
        app_runtime::RenderStats &renderStats)
    {
        if (!runtime.effects.sparkler)
        {
            return;
        }

        static std::vector<internal::SparkPointVertex> pointVertices;
        static std::vector<internal::SparkTrailVertex> trailVertices;
        pointVertices.clear();
        trailVertices.clear();

        if (pointVertices.capacity() < systems.sparkler.particles.size())
        {
            pointVertices.reserve(systems.sparkler.particles.size());
        }
        if (trailVertices.capacity() < systems.sparkler.particles.size() * 2)
        {
            trailVertices.reserve(systems.sparkler.particles.size() * 2);
        }

        for (const app_runtime::Particle &particle : systems.sparkler.particles)
        {
            if (!particle.active)
            {
                continue;
            }

            const glm::vec4 color = internal::evaluateParticleColor(particle);

            internal::SparkPointVertex point;
            point.position = particle.position;
            point.color = color;
            pointVertices.push_back(point);

            if (particle.hasPreviousPosition)
            {
                internal::SparkTrailVertex from;
                from.position = particle.origin;
                from.color = glm::vec4(color.r, color.g, color.b, color.a * config::kSparklerTrailAlphaScale);

                internal::SparkTrailVertex to;
                to.position = particle.position;
                to.color = glm::vec4(color.r, color.g, color.b, color.a * config::kSparklerTrailAlphaScale);

                trailVertices.push_back(from);
                trailVertices.push_back(to);
            }
        }

        if (pointVertices.empty())
        {
            return;
        }

        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        if (!trailVertices.empty())
        {
            glUseProgram(renderer.trailProgram);
            glUniformMatrix4fv(renderer.trailView, 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(renderer.trailProjection, 1, GL_FALSE, glm::value_ptr(projection));
            glLineWidth(1.5f);

            glBindVertexArray(renderer.trailVao);
            glBindBuffer(GL_ARRAY_BUFFER, renderer.trailVbo);
            glBufferSubData(
                GL_ARRAY_BUFFER,
                0,
                static_cast<GLsizeiptr>(trailVertices.size() * sizeof(internal::SparkTrailVertex)),
                trailVertices.data());
            glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(trailVertices.size()));
            renderStats.drawCalls += 1;
        }

        glUseProgram(renderer.pointProgram);
        glUniformMatrix4fv(renderer.pointView, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(renderer.pointProjection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(renderer.pointSize, config::kSparklerPointSizePixels);
        glUniform1i(renderer.pointSparkTex, 0);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, renderer.sparkTexture);

        glBindVertexArray(renderer.pointVao);
        glBindBuffer(GL_ARRAY_BUFFER, renderer.pointVbo);
        glBufferSubData(
            GL_ARRAY_BUFFER,
            0,
            static_cast<GLsizeiptr>(pointVertices.size() * sizeof(internal::SparkPointVertex)),
            pointVertices.data());
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(pointVertices.size()));
        renderStats.drawCalls += 1;
        renderStats.renderedParticles += static_cast<int>(pointVertices.size());

        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }
}
