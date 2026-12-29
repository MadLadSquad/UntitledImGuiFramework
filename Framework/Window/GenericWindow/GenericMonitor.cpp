#include "GenericMonitor.hpp"
#include "GenericWindow.hpp"
#include <Core/Interfaces/WindowInterface.hpp>

UImGui::FVector4 UImGui::Monitor::getWorkArea() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getWorkArea(data);
#else
    return FVector4{ 0.0f, 0.0f, 0.0f, 0.0f };
#endif
}

double UImGui::Monitor::getContentScale() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getContentScale(data);
#else
    return 1.0;
#endif
}

UImGui::String UImGui::Monitor::getName() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getName(data);
#else
    return "";
#endif
}

UImGui::FVector2 UImGui::Monitor::getSize() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getSize(data);
#else
    return FVector2{ 0.0f, 0.0f };
#endif
}

float UImGui::Monitor::getPixelDensity() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getPixelDensity(data);
#else
    return 1.0f;
#endif
}

void* UImGui::Monitor::getPlatformHandle() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getPlatformHandle(data);
#else
    return nullptr;
#endif
}

UImGui::TVector<UImGui::VideoMode> UImGui::Monitor::getVideoModes() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getVideoModes(data);
#else
    return {};
#endif
}

UImGui::VideoMode UImGui::Monitor::getCurrentVideoMode() const noexcept
{
#ifndef __EMSCRIPTEN__
    return Window::get()->monitor->getCurrentVideoMode(data);
#else
    return VideoMode{ 0, 0, 0 };
#endif
}

UImGui::MonitorData& UImGui::Monitor::get() noexcept
{
    return data;
}
