#include "CMonitor.h"
#include <Core/Interfaces/WindowInterface.hpp>
#include <Window/GenericWindow/GenericMonitor.hpp>
#include <Global.hpp>

#define cast(x) reinterpret_cast<UImGui::Monitor*>(x)

UImGui_FVector4 UImGui_Monitor_getWorkArea(UImGui_MonitorData* data)
{
    return cast(data)->getWorkArea();
}

double UImGui_Monitor_getContentScale(UImGui_MonitorData* data)
{
    return cast(data)->getContentScale();
}

UImGui_String UImGui_Monitor_getName(UImGui_MonitorData* data)
{
    return cast(data)->getName();
}

UImGui_FVector2 UImGui_Monitor_getSize(UImGui_MonitorData* data)
{
    return cast(data)->getSize();
}

float UImGui_Monitor_getPixelDensity(UImGui_MonitorData* data)
{
    return cast(data)->getPixelDensity();
}

void* UImGui_Monitor_getPlatformHandle(UImGui_MonitorData* data)
{
    return cast(data)->getPlatformHandle();
}

UImGui_VideoMode* UImGui_Monitor_getVideoModes(UImGui_MonitorData* data, size_t* size)
{
    auto& modes = UImGui::Global::get().deallocationStruct.videoModes;
    modes = cast(data)->getVideoModes();
    *size = modes.size();
    return modes.empty() ? nullptr : modes.data();
}

UImGui_VideoMode UImGui_Monitor_getCurrentVideoMode(UImGui_MonitorData* data)
{
    return cast(data)->getCurrentVideoMode();
}

class CGenericMonitor final : public UImGui::GenericMonitor
{
public:
    UImGui::FVector4 getWorkArea(UImGui::MonitorData& data) noexcept override
    {
        return getWorkAreaFun(&data);
    }

    UImGui::FVector2 getSize(UImGui::MonitorData& data) noexcept override
    {
        return getSizeFun(&data);
    }

    UImGui::String getName(UImGui::MonitorData& data) noexcept override
    {
        return getNameFun(&data);
    }

    double getContentScale(UImGui::MonitorData& data) noexcept override
    {
        return getContentScaleFun(&data);
    }

    float getPixelDensity(UImGui::MonitorData& data) noexcept override
    {
        return getPixelDensityFun(&data);
    }

    void* getPlatformHandle(UImGui::MonitorData& data) noexcept override
    {
        return getPlatformHandleFun(&data);
    }

    UImGui::TVector<UImGui::VideoMode> getVideoModes(UImGui::MonitorData& data) noexcept override
    {
        size_t size = 0;
        const auto* modes = getVideoModesFun(&data, &size);
        if (modes == nullptr)
            return {};
        return UImGui::TVector<UImGui::VideoMode>(modes, modes + size);
    }

    UImGui::VideoMode getCurrentVideoMode(UImGui::MonitorData& data) noexcept override
    {
        return getCurrentVideoModeFun(&data);
    }

    UImGui_FVector4(*getWorkAreaFun)(UImGui_MonitorData*){};
    double(*getContentScaleFun)(UImGui_MonitorData*){};
    UImGui_String(*getNameFun)(UImGui_MonitorData*){};
    UImGui_FVector2(*getSizeFun)(UImGui_MonitorData*){};
    float(*getPixelDensityFun)(UImGui_MonitorData*){};
    void*(*getPlatformHandleFun)(UImGui_MonitorData*){};
    UImGui_VideoMode*(*getVideoModesFun)(UImGui_MonitorData*, size_t*){};
    UImGui_VideoMode(*getCurrentVideoModeFun)(UImGui_MonitorData*){};
};

UImGui_CGenericMonitor* UImGui_CGenericMonitor_allocate(
                                                            UImGui_FVector4(*getWorkArea)(UImGui_MonitorData*),
                                                            double(*getContentScale)(UImGui_MonitorData*),
                                                            UImGui_String(*getName)(UImGui_MonitorData*),
                                                            UImGui_FVector2(*getSize)(UImGui_MonitorData*),
                                                            float(*getPixelDensity)(UImGui_MonitorData*),
                                                            void*(*getPlatformHandle)(UImGui_MonitorData*),
                                                            UImGui_VideoMode*(*getVideoModes)(UImGui_MonitorData*, size_t*),
                                                            UImGui_VideoMode(*getCurrentVideoMode)(UImGui_MonitorData*)
                                                        )
{
    auto* result = new CGenericMonitor{};
    result->getWorkAreaFun = getWorkArea;
    result->getContentScaleFun = getContentScale;
    result->getNameFun = getName;
    result->getSizeFun = getSize;
    result->getPixelDensityFun = getPixelDensity;
    result->getPlatformHandleFun = getPlatformHandle;
    result->getVideoModesFun = getVideoModes;
    result->getCurrentVideoModeFun = getCurrentVideoMode;
    return result;
}

void UImGui_CGenericMonitor_free(UImGui_CGenericMonitor* monitor)
{
    delete static_cast<CGenericMonitor*>(monitor);
}
