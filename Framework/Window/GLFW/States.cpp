#include "WindowGLFW.hpp"
#include <imgui.h>
#include <GLFW/glfw3.h>
#include <algorithm>

void UImGui::WindowGLFW::focusWindow() noexcept
{
    glfwFocusWindow(window);
}

UImGui::WindowFullscreenMode UImGui::WindowGLFW::getWindowFullscreen() noexcept
{
    return currentFullscreenMode;
}

UImGui::WindowFullscreenMode& UImGui::WindowGLFW::getWindowFullscreenSetting() noexcept
{
    return windowData.fullscreen;
}

// Wayland neither reports nor accepts window positions, and macOS keeps an undecorated window that covers the screen
// under its menu bar, so on both borderless goes through GLFW's own fullscreen at the monitor's current mode instead,
// which is a fullscreen window that doesn't change the mode
static bool canPlaceWindows() noexcept
{
#if defined(__EMSCRIPTEN__) || defined(__APPLE__)
    return false;
#else
    return glfwGetPlatform() != GLFW_PLATFORM_WAYLAND;
#endif
}

// Where a window of the given size goes to sit in the middle of the monitor's work area
static void centreOnMonitor(GLFWmonitor* monitor, const int width, const int height, int& x, int& y) noexcept
{
#ifndef __EMSCRIPTEN__
    int areaX = 0, areaY = 0, areaWidth = 0, areaHeight = 0;
    glfwGetMonitorWorkarea(monitor, &areaX, &areaY, &areaWidth, &areaHeight);
    x = areaX + std::max((areaWidth - width) / 2, 0);
    y = areaY + std::max((areaHeight - height) / 2, 0);
#endif
}

void UImGui::WindowGLFW::setWindowFullscreen(WindowFullscreenMode mode, Monitor monitor, const VideoMode videoMode) noexcept
{
#ifdef __EMSCRIPTEN__
    // There is one canvas and no monitors, and the browser's fullscreen doesn't change modes
    if (mode == UIMGUI_WINDOW_FULLSCREEN_MODE_BORDERLESS)
        mode = UIMGUI_WINDOW_FULLSCREEN_MODE_EXCLUSIVE;
#endif
    auto* target = reinterpret_cast<GLFWmonitor*>(monitor.get().id);

    // Remembered in screen coordinates, which is what glfwSetWindowMonitor expects back. windowSizeS is the
    // framebuffer size and is not interchangeable with it on a scaled display. Read every time the window is still
    // windowed, so that a windowed window moved to another monitor starts from where it is now
    if (currentFullscreenMode == UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED)
    {
        if (mode != UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED && glfwGetWindowAttrib(window, GLFW_MAXIMIZED))
            glfwRestoreWindow(window);
        glfwGetWindowPos(window, &windowedRect[0], &windowedRect[1]);
        glfwGetWindowSize(window, &windowedRect[2], &windowedRect[3]);
#ifndef __EMSCRIPTEN__
        bWindowedDecorated = glfwGetWindowAttrib(window, GLFW_DECORATED);
#endif
    }

    if (mode == UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED)
    {
        // A window created fullscreen has no windowed geometry to go back to, so fall back to the configured size,
        // in the middle of the monitor
        const bool bNoGeometry = windowedRect[2] <= 0 || windowedRect[3] <= 0;
        if (bNoGeometry)
        {
            windowedRect[2] = CAST(int, windowSizeS.x);
            windowedRect[3] = CAST(int, windowSizeS.y);
            if (target == nullptr)
                target = glfwGetPrimaryMonitor();
        }

        // Otherwise moved over only when asked for a monitor it isn't already on
        if (target != nullptr && canPlaceWindows())
        {
#ifndef __EMSCRIPTEN__
            int areaX = 0, areaY = 0, areaWidth = 0, areaHeight = 0;
            glfwGetMonitorWorkarea(target, &areaX, &areaY, &areaWidth, &areaHeight);
            const int centreX = windowedRect[0] + windowedRect[2] / 2;
            const int centreY = windowedRect[1] + windowedRect[3] / 2;
            if (bNoGeometry || centreX < areaX || centreY < areaY || centreX >= areaX + areaWidth || centreY >= areaY + areaHeight)
                centreOnMonitor(target, windowedRect[2], windowedRect[3], windowedRect[0], windowedRect[1]);
#endif
        }

#ifndef __EMSCRIPTEN__
        glfwSetWindowAttrib(window, GLFW_DECORATED, bWindowedDecorated);
#endif
        glfwSetWindowMonitor(window, nullptr, windowedRect[0], windowedRect[1], windowedRect[2], windowedRect[3], GLFW_DONT_CARE);
        currentFullscreenMode = mode;
        return;
    }

    if (target == nullptr)
        target = glfwGetPrimaryMonitor();
    if (target == nullptr)
    {
        Logger::log("Couldn't switch to fullscreen because no monitor was found!", ULOG_LOG_TYPE_WARNING);
        return;
    }

    const GLFWvidmode* current = glfwGetVideoMode(target);
    if (current == nullptr)
    {
        Logger::log("Couldn't switch to fullscreen because the monitor's video mode couldn't be queried!", ULOG_LOG_TYPE_WARNING);
        return;
    }

    if (mode == UIMGUI_WINDOW_FULLSCREEN_MODE_EXCLUSIVE)
    {
        int width = current->width;
        int height = current->height;
        int refreshRate = current->refreshRate;
#ifndef __EMSCRIPTEN__
        // Only a mode the monitor lists. GLFW would otherwise pick the closest one by itself, which is rarely the one
        // that was asked for
        if (videoMode.width > 0 && videoMode.height > 0)
        {
            int count = 0;
            const GLFWvidmode* modes = glfwGetVideoModes(target, &count);
            bool bSupported = false;
            for (int i = 0; i < count && modes != nullptr; i++)
            {
                if (modes[i].width == videoMode.width && modes[i].height == videoMode.height &&
                    (videoMode.refreshRate <= 0 || modes[i].refreshRate == videoMode.refreshRate))
                {
                    bSupported = true;
                    refreshRate = modes[i].refreshRate;
                }
            }

            if (bSupported)
            {
                width = videoMode.width;
                height = videoMode.height;
            }
            else
                Logger::log("The monitor doesn't support the requested video mode, using its current one instead", ULOG_LOG_TYPE_WARNING);
        }
#endif
        // Some displays, virtual ones among them, report no refresh rate at all
        glfwSetWindowMonitor(window, target, 0, 0, width, height, refreshRate > 0 ? refreshRate : GLFW_DONT_CARE);
    }
    else if (!canPlaceWindows())
        glfwSetWindowMonitor(window, target, 0, 0, current->width, current->height, current->refreshRate > 0 ? current->refreshRate : GLFW_DONT_CARE);
    else
    {
#ifndef __EMSCRIPTEN__
        int x = 0, y = 0;
        glfwGetMonitorPos(target, &x, &y);

        glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_FALSE);
        // Out of exclusive fullscreen first, if it was in it, and then over the whole of the monitor
        glfwSetWindowMonitor(window, nullptr, x, y, current->width, current->height, GLFW_DONT_CARE);
#endif
    }
    currentFullscreenMode = mode;
}

UImGui::FVector2 UImGui::WindowGLFW::getWindowRestoredSize() noexcept
{
    if (currentFullscreenMode == UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED || windowedRect[2] <= 0 || windowedRect[3] <= 0)
        return getWindowSizeInScreenCoords();
    return { CAST(float, windowedRect[2]), CAST(float, windowedRect[3]) };
}

bool& UImGui::WindowGLFW::getWindowFocusedSetting() noexcept
{
    return windowData.bFocused;
}

bool UImGui::WindowGLFW::getWindowCurrentlyFocused() noexcept
{
    return glfwGetWindowAttrib(window, GLFW_FOCUSED);
}

void UImGui::WindowGLFW::pushWindowFocusCallback(const std::function<void(bool)>& f) noexcept
{
    windowFocusCallbackList.push_back(f);
}

void UImGui::WindowGLFW::iconifyWindow() noexcept
{
    glfwIconifyWindow(window);
}

void UImGui::WindowGLFW::restoreWindowState() noexcept
{
    glfwRestoreWindow(window);
}

void UImGui::WindowGLFW::pushWindowIconifyCallback(const std::function<void(bool)>& f) noexcept
{
    windowIconifiedCallbackList.push_back(f);
}

bool UImGui::WindowGLFW::getWindowIconified() noexcept
{
    return glfwGetWindowAttrib(window, GLFW_ICONIFIED);
}

bool UImGui::WindowGLFW::getCurrentWindowDecoratedState() noexcept
{
    return glfwGetWindowAttrib(window, GLFW_DECORATED);
}

bool& UImGui::WindowGLFW::getWindowDecoratedSetting() noexcept
{
    return windowData.bDecorated;
}

void UImGui::WindowGLFW::setWindowDecorated(const bool bDecorated) noexcept
{
    glfwSetWindowAttrib(window, GLFW_DECORATED, bDecorated);
}

UImGui::FVector4 UImGui::WindowGLFW::getWindowDecorationFrameDistances() noexcept
{
    int x = 0, y = 0, z = 0, w = 0;
    glfwGetWindowFrameSize(window, &x, &y, &z, &w);
    const FVector4 val = { CAST(float, x), CAST(float, y), CAST(float, z), CAST(float, w) };
    return val;
}

void UImGui::WindowGLFW::pushWindowRefreshCallback(const std::function<void()>& f) noexcept
{
    windowRefreshCallbackList.push_back(f);
}

void UImGui::WindowGLFW::maximiseWindow() noexcept
{
    glfwMaximizeWindow(window);
}

bool& UImGui::WindowGLFW::getWindowMaximisedSetting() noexcept
{
    return windowData.bMaximised;
}

void UImGui::WindowGLFW::pushWindowMaximiseCallback(const std::function<void(bool)>& f) noexcept
{
    windowMaximisedCallbackList.push_back(f);
}

bool UImGui::WindowGLFW::getWindowCurrentlyMaximised() noexcept
{
    return glfwGetWindowAttrib(window, GLFW_MAXIMIZED);
}

void UImGui::WindowGLFW::requestWindowAttention() noexcept
{
    glfwRequestWindowAttention(window);
}

void UImGui::WindowGLFW::hideWindow() noexcept
{
    glfwHideWindow(window);
}

void UImGui::WindowGLFW::showWindow() noexcept
{
    glfwShowWindow(window);
}

bool& UImGui::WindowGLFW::getWindowHiddenSetting() noexcept
{
    return windowData.bHidden;
}

bool UImGui::WindowGLFW::getWindowCurrentlyHidden() noexcept
{
    return !glfwGetWindowAttrib(window, GLFW_VISIBLE);
}

void UImGui::WindowGLFW::saveSettings(const bool bSaveKeybinds) noexcept
{
    GenericWindow::saveSettings(bSaveKeybinds);
}

void UImGui::WindowGLFW::refreshSettings() noexcept
{
    setTitle(windowData.name.c_str());
    setIcon(windowData.iconLocation.c_str());

    setWindowSizeInScreenCoords(windowSizeS);

    // A windowed window with no monitor of its own stays wherever it is
    const bool bStayPut = windowData.fullscreen == UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED && windowData.monitorName.empty();
    setWindowFullscreen(windowData.fullscreen, bStayPut ? Monitor{} : getWindowMonitorFromSetting(), windowData.videoMode);
    setWindowResizeable(windowData.bResizeable);

    setWindowSurfaceTransparent(windowData.bSurfaceTransparent);
    if (windowData.bSurfaceTransparent)
        glfwSetWindowOpacity(window, ImGui::GetStyle().Colors[ImGuiCol_WindowBg].w);

    windowData.bHidden ? hideWindow() : showWindow();
    if (windowData.bFocused)
        focusWindow();

    setSizeLimitByAspectRatio(windowData.aspectRatioSizeLimit);
    const auto sizeLimits = windowData.sizeLimits;
    setSizeLimits({ sizeLimits.x, sizeLimits.y }, { sizeLimits.z, sizeLimits.w });

    setWindowDecorated(windowData.bDecorated);
    if (windowData.bMaximised)
        maximiseWindow();
    else
        restoreWindowState();
}

void UImGui::WindowGLFW::close() noexcept
{
    glfwSetWindowShouldClose(window, true);
}

void UImGui::WindowGLFW::pushWindowCloseCallback(const std::function<void()>& f) noexcept
{
    windowCloseCallbackList.push_back(f);
}

bool UImGui::WindowGLFW::getWindowSurfaceTransparent() noexcept
{
    // The real state of the framebuffer, which is decided at creation time and cannot change afterwards. It is deliberately
    // not the same thing as getWindowSurfaceTransparentSetting(), which is the requested value that gets saved to config
    return glfwGetWindowAttrib(window, GLFW_TRANSPARENT_FRAMEBUFFER);
}

void UImGui::WindowGLFW::setWindowSurfaceTransparent(const bool bTransparent) noexcept
{
    // Setting the surface transparency settings is only possible during the window creation
    // phase and is controlled by the Window.yaml setting
}

bool& UImGui::WindowGLFW::getWindowSurfaceTransparentSetting() noexcept
{
    return windowData.bSurfaceTransparent;
}

void UImGui::WindowGLFW::pushWindowOSDragDropCallback(const std::function<void(const FString&)>& f) noexcept
{
    dragDropPathCallbackList.push_back(f);
}
