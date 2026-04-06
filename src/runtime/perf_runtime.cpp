#include <algorithm>
#include <iostream>
#include <runtime/perf_runtime.h>
#include <gfx/shader_utils.h>
#include <glm/gtc/type_ptr.hpp>

namespace perf_runtime
{
    namespace
    {
        bool pressedOnce(GLFWwindow *window, int key, bool &latch)
        {
            const bool isPressed = glfwGetKey(window, key) == GLFW_PRESS;
            const bool triggered = isPressed && !latch;
            latch = isPressed;
            return triggered;
        }

        void buildGraphLine(
            const app_runtime::FpsSeries &series,
            float xMin,
            float xMax,
            float yMin,
            float yMax,
            float fpsMin,
            float fpsMax,
            std::vector<glm::vec2> &line)
        {
            line.clear();
            if (series.count < 2)
            {
                return;
            }

            const int samples = series.count;
            for (int i = 0; i < samples; ++i)
            {
                const int index = (series.head - samples + i + app_runtime::FPS_GRAPH_SAMPLES) % app_runtime::FPS_GRAPH_SAMPLES;
                const float t = samples > 1 ? static_cast<float>(i) / static_cast<float>(samples - 1) : 0.0f;
                const float x = glm::mix(xMin, xMax, t);
                const float normalizedFps = std::clamp((series.values[index] - fpsMin) / std::max(0.001f, fpsMax - fpsMin), 0.0f, 1.0f);
                const float y = glm::mix(yMin, yMax, normalizedFps);
                line.push_back(glm::vec2(x, y));
            }
        }

        void drawLineStrip(GraphRenderer &renderer, const std::vector<glm::vec2> &vertices, const glm::vec3 &color)
        {
            if (vertices.empty())
            {
                return;
            }

            glUseProgram(renderer.shaderProgram);
            glUniform3fv(renderer.uniforms.color, 1, glm::value_ptr(color));
            glBindVertexArray(renderer.vao);
            glBindBuffer(GL_ARRAY_BUFFER, renderer.vbo);
            glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(glm::vec2)), vertices.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_LINE_STRIP, 0, static_cast<GLsizei>(vertices.size()));
            glBindVertexArray(0);
        }
    }

    LineUniforms LineUniforms::query(GLuint shaderProgram)
    {
        LineUniforms uniforms;
        uniforms.color = glGetUniformLocation(shaderProgram, "uColor");
        return uniforms;
    }

    bool createGraphRenderer(GraphRenderer &renderer)
    {
        const std::string vertexShaderCode = shader_utils::readTextFile("shaders/line.vert");
        const std::string fragmentShaderCode = shader_utils::readTextFile("shaders/line.frag");
        if (vertexShaderCode.empty() || fragmentShaderCode.empty())
        {
            std::cout << "Missing line shaders (shaders/line.vert, shaders/line.frag)." << std::endl;
            return false;
        }

        renderer.shaderProgram = shader_utils::createShaderProgram(vertexShaderCode.c_str(), fragmentShaderCode.c_str());
        if (renderer.shaderProgram == 0)
        {
            return false;
        }

        renderer.uniforms = LineUniforms::query(renderer.shaderProgram);
        glGenVertexArrays(1, &renderer.vao);
        glGenBuffers(1, &renderer.vbo);

        glBindVertexArray(renderer.vao);
        glBindBuffer(GL_ARRAY_BUFFER, renderer.vbo);
        glBufferData(GL_ARRAY_BUFFER, 4096 * sizeof(glm::vec2), nullptr, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(sizeof(glm::vec2)), (void *)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
        return true;
    }

    void destroyGraphRenderer(GraphRenderer &renderer)
    {
        if (renderer.vao != 0)
        {
            glDeleteVertexArrays(1, &renderer.vao);
            renderer.vao = 0;
        }
        if (renderer.vbo != 0)
        {
            glDeleteBuffers(1, &renderer.vbo);
            renderer.vbo = 0;
        }
        if (renderer.shaderProgram != 0)
        {
            glDeleteProgram(renderer.shaderProgram);
            renderer.shaderProgram = 0;
        }
    }

    void renderFpsGraphOverlay(GraphRenderer &renderer, const app_runtime::PerformanceMonitor &monitor)
    {
        const float xMin = -0.95f;
        const float xMax = -0.18f;
        const float yMin = 0.62f;
        const float yMax = 0.95f;

        float minFps = 30.0f;
        float maxFps = 160.0f;
        const auto inspectSeries = [&](const app_runtime::FpsSeries &series)
        {
            for (int i = 0; i < series.count; ++i)
            {
                const int index = (series.head - series.count + i + app_runtime::FPS_GRAPH_SAMPLES) % app_runtime::FPS_GRAPH_SAMPLES;
                minFps = std::min(minFps, series.values[index]);
                maxFps = std::max(maxFps, series.values[index]);
            }
        };
        inspectSeries(monitor.beforeInstancing);
        inspectSeries(monitor.afterInstancing);

        minFps = std::max(5.0f, minFps * 0.8f);
        maxFps = std::max(minFps + 1.0f, maxFps * 1.1f);

        std::vector<glm::vec2> border = {
            {xMin, yMin},
            {xMax, yMin},
            {xMax, yMax},
            {xMin, yMax},
            {xMin, yMin}};

        std::vector<glm::vec2> lineBefore;
        std::vector<glm::vec2> lineAfter;
        buildGraphLine(monitor.beforeInstancing, xMin + 0.01f, xMax - 0.01f, yMin + 0.01f, yMax - 0.01f, minFps, maxFps, lineBefore);
        buildGraphLine(monitor.afterInstancing, xMin + 0.01f, xMax - 0.01f, yMin + 0.01f, yMax - 0.01f, minFps, maxFps, lineAfter);

        glDisable(GL_DEPTH_TEST);
        drawLineStrip(renderer, border, glm::vec3(0.75f, 0.75f, 0.82f));
        drawLineStrip(renderer, lineBefore, glm::vec3(0.98f, 0.36f, 0.22f));
        drawLineStrip(renderer, lineAfter, glm::vec3(0.1f, 0.95f, 0.4f));
        glEnable(GL_DEPTH_TEST);
    }

    void updatePerformanceMonitor(
        app_runtime::PerformanceMonitor &monitor,
        const app_runtime::RuntimeControl &runtime,
        float deltaTime,
        const app_runtime::RenderStats &stats)
    {
        if (deltaTime <= 0.00001f)
        {
            return;
        }

        monitor.lastFrameFps = 1.0f / deltaTime;
        if (runtime.snowInstancingEnabled)
        {
            monitor.afterInstancing.push(monitor.lastFrameFps);
        }
        else
        {
            monitor.beforeInstancing.push(monitor.lastFrameFps);
        }

        monitor.reportTimer += deltaTime;
        if (monitor.reportTimer >= 1.0)
        {
            monitor.reportTimer = 0.0;
            const float avgBefore = monitor.beforeInstancing.average();
            const float avgAfter = monitor.afterInstancing.average();
            const float speedup = avgBefore > 0.01f ? (avgAfter / avgBefore) : 0.0f;
            std::cout
                << "FPS now=" << monitor.lastFrameFps
                << " | avgBefore=" << avgBefore
                << " | avgAfter=" << avgAfter
                << " | speedup=" << speedup
                << " | drawCalls=" << stats.drawCalls
                << " | particles=" << stats.renderedParticles
                << " | snowMode=" << (runtime.snowInstancingEnabled ? "INSTANCED" : "BASELINE")
                << std::endl;
        }
    }

    void printRuntimeHelp()
    {
        std::cout << "Particle controls:" << std::endl;
        std::cout << "  [1] Sparkler on/off" << std::endl;
        std::cout << "  [2] Smoke on/off" << std::endl;
        std::cout << "  [3] Snow on/off" << std::endl;
        std::cout << "  [4] Clouds on/off" << std::endl;
        std::cout << "  [5] Fireworks on/off" << std::endl;
        std::cout << "  [6] Portal on/off" << std::endl;
        std::cout << "  [I] Toggle benchmark mode baseline/instanced" << std::endl;
        std::cout << "  [G] Toggle FPS graph overlay" << std::endl;
        std::cout << "  [R] Reset FPS measurements" << std::endl;
        std::cout << "  [H] Print this help" << std::endl;
    }

    void processRuntimeHotkeys(
        GLFWwindow *window,
        app_runtime::RuntimeControl &runtime,
        app_runtime::PerformanceMonitor &monitor,
        app_runtime::HotkeyLatchState &latches)
    {
        if (pressedOnce(window, GLFW_KEY_1, latches.key1))
            runtime.effects.sparkler = !runtime.effects.sparkler;
        if (pressedOnce(window, GLFW_KEY_2, latches.key2))
            runtime.effects.smoke = !runtime.effects.smoke;
        if (pressedOnce(window, GLFW_KEY_3, latches.key3))
            runtime.effects.snow = !runtime.effects.snow;
        if (pressedOnce(window, GLFW_KEY_4, latches.key4))
            runtime.effects.clouds = !runtime.effects.clouds;
        if (pressedOnce(window, GLFW_KEY_5, latches.key5))
            runtime.effects.fireworks = !runtime.effects.fireworks;
        if (pressedOnce(window, GLFW_KEY_6, latches.key6))
            runtime.effects.portal = !runtime.effects.portal;

        if (pressedOnce(window, GLFW_KEY_I, latches.keyI))
        {
            runtime.snowInstancingEnabled = !runtime.snowInstancingEnabled;
            std::cout << "snowInstancingEnabled=" << runtime.snowInstancingEnabled << std::endl;
        }

        if (pressedOnce(window, GLFW_KEY_G, latches.keyG))
        {
            runtime.showGraphOverlay = !runtime.showGraphOverlay;
            std::cout << "showGraphOverlay=" << runtime.showGraphOverlay << std::endl;
        }

        if (pressedOnce(window, GLFW_KEY_R, latches.keyR))
        {
            monitor.beforeInstancing.reset();
            monitor.afterInstancing.reset();
            std::cout << "FPS benchmark data reset." << std::endl;
        }

        if (pressedOnce(window, GLFW_KEY_H, latches.keyH))
        {
            printRuntimeHelp();
        }
    }
}
