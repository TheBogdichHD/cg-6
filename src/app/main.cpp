#include <algorithm>
#include <cstdio>
#include <random>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <core/input_controller.h>
#include <runtime/particle_config.h>
#include <gfx/window_utils.h>
#include <runtime/app_runtime_types.h>
#include <runtime/particle_runtime.h>
#include <runtime/perf_runtime.h>

namespace
{
    constexpr int WINDOW_WIDTH = 1200;
    constexpr int WINDOW_HEIGHT = 800;
    constexpr float FOV_DEGREES = 45.0f;
    constexpr float NEAR_PLANE = 0.1f;
    constexpr float FAR_PLANE = 100.0f;
    constexpr float CLEAR_R = 0.07f;
    constexpr float CLEAR_G = 0.08f;
    constexpr float CLEAR_B = 0.12f;
    constexpr float CLEAR_A = 1.0f;

    struct FrameParticleScratch
    {
        std::vector<app_runtime::ParticleGpuInstance> sharedInstances;
        std::vector<app_runtime::ParticleGpuInstance> cloudInstances;
        std::vector<app_runtime::ParticleGpuInstance> snowInstances;
    };

    void updateWindowTitle(
        GLFWwindow *window,
        const app_runtime::RuntimeControl &runtime,
        const app_runtime::PerformanceMonitor &monitor,
        const app_runtime::RenderStats &renderStats,
        float deltaTime)
    {
        static float titleUpdateAccumulator = 0.0f;
        titleUpdateAccumulator += deltaTime;
        if (titleUpdateAccumulator < 0.25f)
        {
            return;
        }
        titleUpdateAccumulator = 0.0f;

        const float avgBefore = monitor.beforeInstancing.average();
        const float avgAfter = monitor.afterInstancing.average();
        const float speedup = avgBefore > 0.01f ? (avgAfter / avgBefore) : 0.0f;

        char titleBuffer[512] = {};
        std::snprintf(
            titleBuffer,
            sizeof(titleBuffer),
            "OpenGL Tasks | FPS %.1f | before %.1f after %.1f x%.2f | mode %s | show MEGA | particles %d draw %d | fx[S%d Sm%d Sn%d C%d F%d P%d]",
            monitor.lastFrameFps,
            avgBefore,
            avgAfter,
            speedup,
            runtime.snowInstancingEnabled ? "INSTANCED" : "BASELINE",
            renderStats.renderedParticles,
            renderStats.drawCalls,
            runtime.effects.sparkler ? 1 : 0,
            runtime.effects.smoke ? 1 : 0,
            runtime.effects.snow ? 1 : 0,
            runtime.effects.clouds ? 1 : 0,
            runtime.effects.fireworks ? 1 : 0,
            runtime.effects.portal ? 1 : 0);
        glfwSetWindowTitle(window, titleBuffer);
    }

    void processFrame(
        GLFWwindow *window,
        input_controller::AppState &appState,
        app_runtime::RuntimeControl &runtime,
        app_runtime::PerformanceMonitor &monitor,
        app_runtime::HotkeyLatchState &hotkeyLatches,
        app_runtime::ParticleSystems &particleSystems,
        std::mt19937 &rng,
        float &deltaTime,
        float &lastFrame)
    {
        const float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        input_controller::processInput(window, deltaTime, appState);
        perf_runtime::processRuntimeHotkeys(window, runtime, monitor, hotkeyLatches);
        particle_runtime::updateParticleSystems(particleSystems, runtime, deltaTime, currentFrame, rng);

        double mouseX = 0.0;
        double mouseY = 0.0;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        input_controller::processMouseLook(appState, mouseX, mouseY);
    }

    void renderFrame(
        GLFWwindow *window,
        const input_controller::AppState &appState,
        const app_runtime::ParticleSystems &particleSystems,
        FrameParticleScratch &scratch,
        particle_runtime::SparklerRenderer &sparklerRenderer,
        particle_runtime::ParticleRenderer &particleRenderer,
        perf_runtime::GraphRenderer &graphRenderer,
        const app_runtime::RuntimeControl &runtime,
        const app_runtime::PerformanceMonitor &monitor,
        app_runtime::RenderStats &renderStats)
    {
        int fbWidth = 1;
        int fbHeight = 1;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);

        const float aspect = static_cast<float>(fbWidth) / static_cast<float>(fbHeight > 0 ? fbHeight : 1);
        const glm::mat4 projection = glm::perspective(glm::radians(FOV_DEGREES), aspect, NEAR_PLANE, FAR_PLANE);
        const glm::mat4 view = glm::lookAt(
            appState.cameraPosition,
            appState.cameraPosition + appState.cameraFront,
            appState.cameraUp);
        const float absoluteTime = static_cast<float>(glfwGetTime());

        glClearColor(CLEAR_R, CLEAR_G, CLEAR_B, CLEAR_A);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        particle_runtime::collectParticleInstances(
            particleSystems,
            runtime,
            scratch.sharedInstances,
            scratch.cloudInstances,
            scratch.snowInstances);

        particle_runtime::renderSparkler(
            sparklerRenderer,
            particleSystems,
            runtime,
            projection,
            view,
            renderStats);

        const glm::vec3 cameraRight = glm::normalize(glm::vec3(view[0][0], view[1][0], view[2][0]));
        const glm::vec3 cameraUp = glm::normalize(glm::vec3(view[0][1], view[1][1], view[2][1]));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);

        particle_runtime::renderParticleInstances(
            particleRenderer,
            projection,
            view,
            cameraRight,
            cameraUp,
            scratch.sharedInstances,
            true,
            particle_runtime::ParticleRenderMode::Soft,
            absoluteTime,
            renderStats);

        particle_runtime::renderParticleInstances(
            particleRenderer,
            projection,
            view,
            cameraRight,
            cameraUp,
            scratch.cloudInstances,
            true,
            particle_runtime::ParticleRenderMode::Cloud,
            absoluteTime,
            renderStats);

        particle_runtime::renderParticleInstances(
            particleRenderer,
            projection,
            view,
            cameraRight,
            cameraUp,
            scratch.snowInstances,
            runtime.snowInstancingEnabled,
            particle_runtime::ParticleRenderMode::Textured,
            absoluteTime,
            renderStats);

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        if (runtime.showGraphOverlay)
        {
            perf_runtime::renderFpsGraphOverlay(graphRenderer, monitor);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    void shutdownApp(
        particle_runtime::SparklerRenderer &sparklerRenderer,
        particle_runtime::ParticleRenderer &particleRenderer,
        perf_runtime::GraphRenderer &graphRenderer)
    {
        particle_runtime::destroySparklerRenderer(sparklerRenderer);
        particle_runtime::destroyParticleRenderer(particleRenderer);
        perf_runtime::destroyGraphRenderer(graphRenderer);
        glfwTerminate();
    }
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    (void)window;
    glViewport(0, 0, width, height);
}

int main()
{
    GLFWwindow *window = window_utils::createWindowAndInitOpenGL(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        "OpenGL Tasks",
        framebuffer_size_callback);
    if (window == nullptr)
    {
        return -1;
    }

    input_controller::AppState appState;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    particle_runtime::ParticleRenderer particleRenderer;
    particle_runtime::SparklerRenderer sparklerRenderer;

    if (!particle_runtime::createSparklerRenderer(
            sparklerRenderer,
            particle_runtime::config::kSparklerPoolSize))
    {
        glfwTerminate();
        return -1;
    }

    if (!particle_runtime::createParticleRenderer(
            particleRenderer,
            particle_runtime::config::kMaxVisibleParticleInstances))
    {
        particle_runtime::destroySparklerRenderer(sparklerRenderer);
        glfwTerminate();
        return -1;
    }

    perf_runtime::GraphRenderer graphRenderer;
    if (!perf_runtime::createGraphRenderer(graphRenderer))
    {
        particle_runtime::destroyParticleRenderer(particleRenderer);
        particle_runtime::destroySparklerRenderer(sparklerRenderer);
        glfwTerminate();
        return -1;
    }

    app_runtime::RuntimeControl runtime;
    app_runtime::PerformanceMonitor monitor;
    app_runtime::HotkeyLatchState hotkeyLatches;
    FrameParticleScratch particleScratch;
    particleScratch.sharedInstances.reserve(particle_runtime::config::kMaxVisibleParticleInstances);
    particleScratch.cloudInstances.reserve(particle_runtime::config::kCloudPoolSize);
    particleScratch.snowInstances.reserve(particle_runtime::config::kSnowPoolSize);
    std::mt19937 rng(1337u);
    app_runtime::ParticleSystems particleSystems;
    particle_runtime::initializeParticleSystems(particleSystems, rng);

    perf_runtime::printRuntimeHelp();

    float lastFrame = static_cast<float>(glfwGetTime());
    float deltaTime = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        processFrame(
            window,
            appState,
            runtime,
            monitor,
            hotkeyLatches,
            particleSystems,
            rng,
            deltaTime,
            lastFrame);

        app_runtime::RenderStats renderStats;
        renderFrame(
            window,
            appState,
            particleSystems,
            particleScratch,
            sparklerRenderer,
            particleRenderer,
            graphRenderer,
            runtime,
            monitor,
            renderStats);

        perf_runtime::updatePerformanceMonitor(monitor, runtime, deltaTime, renderStats);
        updateWindowTitle(window, runtime, monitor, renderStats, deltaTime);
    }

    shutdownApp(sparklerRenderer, particleRenderer, graphRenderer);
    return 0;
}
