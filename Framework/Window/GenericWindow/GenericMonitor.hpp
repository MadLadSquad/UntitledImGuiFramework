#pragma once
#include <Core/Types.hpp>
#include <C/Window/CMonitor.h>

namespace UImGui
{
    typedef UImGui_MonitorData MonitorData;
    typedef UImGui_VideoMode VideoMode;
    typedef UImGui_WindowFullscreenMode WindowFullscreenMode;

    class UIMGUI_PUBLIC_API GenericMonitor
    {
    public:
        GenericMonitor() noexcept = default;
        virtual ~GenericMonitor() = default;

        virtual FVector4 getWorkArea(MonitorData& data) noexcept = 0;
        virtual FVector2 getSize(MonitorData& data) noexcept = 0;

        virtual String getName(MonitorData& data) noexcept = 0;

        virtual double getContentScale(MonitorData& data) noexcept = 0;
        virtual float getPixelDensity(MonitorData& data) noexcept = 0;

        virtual void* getPlatformHandle(MonitorData& data) noexcept = 0;

        // The video modes the monitor supports, sorted from the smallest to the largest
        virtual TVector<VideoMode> getVideoModes(MonitorData& data) noexcept = 0;
        virtual VideoMode getCurrentVideoMode(MonitorData& data) noexcept = 0;
    };

    class UIMGUI_PUBLIC_API Monitor
    {
    public:
        Monitor() noexcept = default;

        // Get the monitor bounds as FVector4 where x = x position, y = y position, z = width, w = height
        // Event safety - begin, style, post-begin
        FVector4 getWorkArea() const noexcept;

        // Get the monitor's content scale
        // Event safety - begin, style, post-begin
        double getContentScale() const noexcept;

        // Get the monitor's name in UTF-8 encoding
        // Event safety - begin, style, post-begin
        String getName() const noexcept;

        // Get the monitor's size
        // Event safety - begin, style, post-begin
        FVector2 getSize() const noexcept;

        // Get the monitor's pixel density
        // Event safety - begin, style, post-begin
        float getPixelDensity() const noexcept;

        // Get the monitor's platform-specific handle
        // Event safety - begin, style, post-begin
        void* getPlatformHandle() const noexcept;

        // Get the video modes the monitor supports, sorted from the smallest to the largest. Empty when there are
        // none to list, as on WASM
        // Event safety - begin, style, post-begin
        TVector<VideoMode> getVideoModes() const noexcept;

        // Get the monitor's current video mode
        // Event safety - begin, style, post-begin
        VideoMode getCurrentVideoMode() const noexcept;

        // Event safety - any time
        MonitorData& get() noexcept;
    private:
        mutable MonitorData data{};
    };
}