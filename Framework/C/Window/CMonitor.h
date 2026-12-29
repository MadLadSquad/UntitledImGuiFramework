#pragma once
#include <C/CTypes.h>
#include <C/CDefines.h>

#ifdef __cplusplus
extern "C"
{
#endif
    typedef void UImGui_CGenericMonitor;

    // Do not create this manually!!! This should be fetched using the UImGui_Window_get*Monitor(s) functions
    typedef struct UIMGUI_PUBLIC_API UImGui_MonitorData
    {
        uintptr_t id;
        void* additionalData;
        size_t additionalDataSize;
    } UImGui_MonitorData;

    // A display mode a monitor supports. A refresh rate of 0 means "unknown" or "don't care"
    typedef struct UIMGUI_PUBLIC_API UImGui_VideoMode
    {
        int32_t width;
        int32_t height;
        int32_t refreshRate;
    } UImGui_VideoMode;

    // How the window occupies the screen
    typedef enum UImGui_WindowFullscreenMode
    {
        // A normal window
        UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED,
        // Covers a whole monitor at its current video mode, without changing that mode
        UIMGUI_WINDOW_FULLSCREEN_MODE_BORDERLESS,
        // Takes over a monitor and switches it to a chosen video mode
        UIMGUI_WINDOW_FULLSCREEN_MODE_EXCLUSIVE,
        UIMGUI_WINDOW_FULLSCREEN_MODE_COUNT
    } UImGui_WindowFullscreenMode;

    // Get the monitor bounds as FVector4 where x = x position, y = y position, z = width, w = height
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API UImGui_FVector4 UImGui_Monitor_getWorkArea(UImGui_MonitorData* data);

    // Get the monitor's content scale
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API double UImGui_Monitor_getContentScale(UImGui_MonitorData* data);

    // Get the monitor's name in UTF-8 encoding
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API UImGui_String UImGui_Monitor_getName(UImGui_MonitorData* data);

    // Get the monitor's size
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API UImGui_FVector2 UImGui_Monitor_getSize(UImGui_MonitorData* data);

    // Get the monitor's pixel density
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API float UImGui_Monitor_getPixelDensity(UImGui_MonitorData* data);

    // Get the monitor's platform-specific handle
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API void* UImGui_Monitor_getPlatformHandle(UImGui_MonitorData* data);

    // Get the video modes the monitor supports, sorted from the smallest to the largest. The array is owned by the
    // framework and stays valid until the next call. Returns NULL and a size of 0 when the monitor has none to list
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API UImGui_VideoMode* UImGui_Monitor_getVideoModes(UImGui_MonitorData* data, size_t* size);

    // Get the monitor's current video mode
    // Event safety - begin, style, post-begin
    UIMGUI_PUBLIC_API UImGui_VideoMode UImGui_Monitor_getCurrentVideoMode(UImGui_MonitorData* data);

    // Allocate a GenericMonitor instance to be used together with a corresponding GenericWindow.
    // getVideoModes returns an array the backend owns, which only has to stay valid until the next call, and writes its
    // length to the size_t*. It may return NULL when the monitor has no modes to list
    // Event safety - Any time
    UIMGUI_PUBLIC_API UImGui_CGenericMonitor* UImGui_CGenericMonitor_allocate(
        UImGui_FVector4(*getWorkArea)(UImGui_MonitorData*),
        double(*getContentScale)(UImGui_MonitorData*),
        UImGui_String(*getName)(UImGui_MonitorData*),
        UImGui_FVector2(*getSize)(UImGui_MonitorData*),
        float(*getPixelDensity)(UImGui_MonitorData*),
        void*(*getPlatformHandle)(UImGui_MonitorData*),
        UImGui_VideoMode*(*getVideoModes)(UImGui_MonitorData*, size_t*),
        UImGui_VideoMode(*getCurrentVideoMode)(UImGui_MonitorData*)
    );

    // CGenericWindow instances automatically call this function in their destructor, but it is given for convenience
    // Event safety - Any time
    UIMGUI_PUBLIC_API void UImGui_CGenericMonitor_free(UImGui_CGenericMonitor* monitor);

#ifdef __cplusplus
}
#endif