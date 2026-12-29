#include "WindowGLFW.hpp"
#include <Core/Components/Instance.hpp>
#include <Renderer/RendererUtils.hpp>
#include <Renderer/GenericRenderer/GenericRenderer.hpp>

#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <ThirdParty/source-libraries/stb_image.h>

UImGui::WindowGLFW::WindowGLFW() noexcept
{
    monitor = dynamic_cast<GenericMonitor*>(&monitorGLFW);
    keys.fill(KeyStateReleased);
}

void UImGui::WindowGLFW::createWindow() noexcept
{
    // Load all config we need
    openConfig();

    // Init GLFW
    if (!glfwInit())
    {
        // createWindow() returns void(changing that would break every custom GenericWindow backend), so there is no way
        // to report the failure to the caller. Returning here would let RendererInternal::start() carry on into
        // renderer->init() with a null window, which segfaults - so bail out loudly instead of crashing later.
        Logger::log("GLFW initialisation failed!", ULOG_LOG_TYPE_ERROR);
        glfwTerminate();
        exit(EXIT_FAILURE);
    }
    Logger::log("Setting up the window", ULOG_LOG_TYPE_NOTE);

    // This is used to set up window hints for the renderer. Read up on creating custom renderers.
    RendererUtils::getRenderer()->setupWindowIntegration();
    configureDefaultHints();

    // The windowed size from the config, which is what leaving fullscreen goes back to, whatever mode the window
    // starts in
    windowedRect[2] = CAST(int, windowSizeS.x);
    windowedRect[3] = CAST(int, windowSizeS.y);

    int width = windowedRect[2];
    int height = windowedRect[3];
    GLFWmonitor* monitor = nullptr;
#ifndef __EMSCRIPTEN__
    // Created straight into exclusive fullscreen, so the monitor only changes modes once. Borderless and windowed
    // windows are created windowed and placed below
    auto startMonitor = getWindowMonitorFromSetting();
    if (windowData.fullscreen == UIMGUI_WINDOW_FULLSCREEN_MODE_EXCLUSIVE)
    {
        monitor = reinterpret_cast<GLFWmonitor*>(startMonitor.get().id);
        if (monitor != nullptr)
        {
            const auto current = startMonitor.getCurrentVideoMode();
            width = current.width;
            height = current.height;
            int refreshRate = current.refreshRate;

            for (const auto& mode : startMonitor.getVideoModes())
            {
                if (mode.width == windowData.videoMode.width && mode.height == windowData.videoMode.height &&
                    (windowData.videoMode.refreshRate <= 0 || mode.refreshRate == windowData.videoMode.refreshRate))
                {
                    width = mode.width;
                    height = mode.height;
                    refreshRate = mode.refreshRate;
                }
            }
            glfwWindowHint(GLFW_REFRESH_RATE, refreshRate > 0 ? refreshRate : GLFW_DONT_CARE);
        }
    }
#endif

    window = glfwCreateWindow(width, height, windowData.name.c_str(), monitor, nullptr);
    if (!window)
    {
        // See the glfwInit failure above - continuing without a window is a guaranteed segfault further down
        Logger::log("GLFW window creation failed!", ULOG_LOG_TYPE_ERROR);
        glfwTerminate();
        exit(EXIT_FAILURE);
    }
    Logger::log("Created window", ULOG_LOG_TYPE_NOTE);

    // Load window icon
    setIcon((Instance::get()->initInfo.contentDir + windowData.iconLocation).c_str());
    setSizeLimits({ windowData.sizeLimits.x, windowData.sizeLimits.y }, { windowData.sizeLimits.z, windowData.sizeLimits.w });
    setSizeLimitByAspectRatio(windowData.aspectRatioSizeLimit);

    Logger::log("Window was created successfully", ULOG_LOG_TYPE_SUCCESS);

#ifndef __EMSCRIPTEN__
    if (monitor != nullptr)
        currentFullscreenMode = UIMGUI_WINDOW_FULLSCREEN_MODE_EXCLUSIVE;
    else if (windowData.fullscreen == UIMGUI_WINDOW_FULLSCREEN_MODE_BORDERLESS)
    {
        // Through windowed mode on the right monitor first, so that leaving borderless later has somewhere to go back to
        setWindowFullscreen(UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED, startMonitor, windowData.videoMode);
        setWindowFullscreen(UIMGUI_WINDOW_FULLSCREEN_MODE_BORDERLESS, startMonitor, windowData.videoMode);
    }
    else if (!windowData.monitorName.empty())
        setWindowFullscreen(UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED, startMonitor, windowData.videoMode);
    // Hints stick around for every window created after this one, dear imgui's secondary viewports included
    glfwWindowHint(GLFW_REFRESH_RATE, GLFW_DONT_CARE);
#endif

    // Set framebuffer size
    int tempx = CAST(int, windowSizeS.x);
    int tempy = CAST(int, windowSizeS.y);

    glfwGetFramebufferSize(window, &tempx, &tempy);

    windowSizeS.x = CAST(float, tempx);
    windowSizeS.y = CAST(float, tempy);

    // The callbacks keep these up to date from here on, but only from the first move or resize. Until then they would
    // read as zero
    glfwGetWindowSize(window, &tempx, &tempy);
    windowSizeInScreenCoords = { CAST(float, tempx), CAST(float, tempy) };
#ifndef __EMSCRIPTEN__
    glfwGetWindowPos(window, &tempx, &tempy);
    windowCurrentPos = { CAST(float, tempx), CAST(float, tempy) };
    windowLastPos = windowCurrentPos;
#endif

    RendererUtils::getRenderer()->setupPostWindowCreation();

    // Set callbacks
    configureCallbacks();
    glfwSetWindowUserPointer(window, this);
}

void UImGui::WindowGLFW::destroyWindow() noexcept
{
    // This is a strange workaround for a Wayland-only crash. Check https://github.com/GLFW/glfw/issues/2744
    glfwPollEvents();

    glfwDestroyWindow(window);
    glfwTerminate();
}

void UImGui::WindowGLFW::configureDefaultHints() const noexcept
{
    glfwWindowHint(GLFW_RESIZABLE, windowData.bResizeable);
#ifndef __EMSCRIPTEN__
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, windowData.bSurfaceTransparent);
    glfwWindowHint(GLFW_VISIBLE, !windowData.bHidden);
    glfwWindowHint(GLFW_FOCUSED, windowData.bFocused);
    glfwWindowHint(GLFW_DECORATED, windowData.bDecorated);
    glfwWindowHint(GLFW_MAXIMIZED, windowData.bMaximised);

#ifdef GLFW_PLATFORM_X11
    glfwWindowHintString(GLFW_X11_CLASS_NAME, Instance::get()->applicationName.c_str());
    glfwWindowHintString(GLFW_X11_INSTANCE_NAME, Instance::get()->applicationName.c_str());
#endif
#ifdef GLFW_PLATFORM_WAYLAND
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, Instance::get()->applicationName.c_str());
#endif
#endif

    Logger::log("Window settings configured", ULOG_LOG_TYPE_NOTE);
}

void UImGui::WindowGLFW::setTitle(const String name) noexcept
{
    glfwSetWindowTitle(window, name);
}

UImGui::String UImGui::WindowGLFW::getTitle() noexcept
{
#ifndef __EMSCRIPTEN__
    return glfwGetWindowTitle(window);
#else
    return "";
#endif
}

void UImGui::WindowGLFW::setTitleSetting(const String name) noexcept
{
    windowData.name = name;
}

UImGui::String UImGui::WindowGLFW::getTitleSetting() noexcept
{
    return windowData.name.c_str();
}

void UImGui::WindowGLFW::setIcon(const String name) noexcept
{
#ifndef __EMSCRIPTEN__
    if (name == nullptr)
    {
        Logger::log("Couldn't load window icon because its location is nullptr!", ULOG_LOG_TYPE_WARNING);
        return;
    }

    GLFWimage images[1];
    images[0].pixels = stbi_load(name, &images[0].width, &images[0].height, nullptr, 4);
    if (images[0].pixels != nullptr)
    {
        currentIconLocation = name;
        glfwSetWindowIcon(window, 1, images);
        stbi_image_free(images[0].pixels);
    }
    else
        Logger::log("Couldn't load the window icon at location: ", ULOG_LOG_TYPE_WARNING, name);
#endif
}

UImGui::String UImGui::WindowGLFW::getIconLocation() noexcept
{
    return currentIconLocation.c_str();
}

UImGui::String UImGui::WindowGLFW::getIconLocationSetting() noexcept
{
    return windowData.iconLocation.c_str();
}

void UImGui::WindowGLFW::setIconLocationSetting(const String location) noexcept
{
    windowData.iconLocation = location;
}


void* UImGui::WindowGLFW::getInternal() noexcept
{
    return window;
}

UImGui::GenericWindow* UImGui::WindowGLFW::get() noexcept
{
    return this;
}
