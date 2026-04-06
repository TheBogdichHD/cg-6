#pragma once

#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <runtime/app_runtime_types.h>

namespace perf_runtime
{
    struct LineUniforms
    {
        GLint color = -1;
        static LineUniforms query(GLuint shaderProgram);
    };

    struct GraphRenderer
    {
        GLuint shaderProgram = 0;
        LineUniforms uniforms;
        GLuint vao = 0;
        GLuint vbo = 0;
    };

    bool createGraphRenderer(GraphRenderer &renderer);
    void destroyGraphRenderer(GraphRenderer &renderer);

    void renderFpsGraphOverlay(GraphRenderer &renderer, const app_runtime::PerformanceMonitor &monitor);

    void updatePerformanceMonitor(
        app_runtime::PerformanceMonitor &monitor,
        const app_runtime::RuntimeControl &runtime,
        float deltaTime,
        const app_runtime::RenderStats &stats);

    void printRuntimeHelp();

    void processRuntimeHotkeys(
        GLFWwindow *window,
        app_runtime::RuntimeControl &runtime,
        app_runtime::PerformanceMonitor &monitor,
        app_runtime::HotkeyLatchState &latches);
}
