#include "GenericWindow.hpp"
#include <Components/Instance.hpp>
#include <Utilities.hpp>
#include <Types.hpp>

UImGui::FVector2 UImGui::GenericWindow::getMousePositionChange() noexcept
{
    const FVector2 ret = mouseOffset;
    mouseOffset = { 0.0f, 0.0f };
    return ret;
}

UImGui::FVector2 UImGui::GenericWindow::getCurrentMousePosition() const noexcept
{
    return mousePos;
}

UImGui::FVector2 UImGui::GenericWindow::getLastMousePosition() const noexcept
{
    return mouseLastPos;
}

UImGui::FVector2 UImGui::GenericWindow::getScroll() noexcept
{
    const FVector2 ret = scroll;
    scroll = { 0.0f, 0.0f };
    return ret;
}

// Indexed by WindowFullscreenMode
static constexpr const char* fullscreenModeNames[UIMGUI_WINDOW_FULLSCREEN_MODE_COUNT] = { "windowed", "borderless", "exclusive" };

UImGui::FString& UImGui::GenericWindow::getWindowMonitorSetting() noexcept
{
    return windowData.monitorName;
}

UImGui::VideoMode& UImGui::GenericWindow::getWindowVideoModeSetting() noexcept
{
    return windowData.videoMode;
}

UImGui::Monitor UImGui::GenericWindow::getWindowMonitorFromSetting() noexcept
{
#ifndef __EMSCRIPTEN__
    if (!windowData.monitorName.empty())
    {
        for (const auto& m : getMonitors())
        {
            const String name = m.getName();
            if (name != nullptr && windowData.monitorName == name)
                return m;
        }
        Logger::log("Couldn't find the monitor named in Window.yaml, using the primary monitor instead. Monitor: ", ULOG_LOG_TYPE_WARNING, windowData.monitorName);
    }
#endif
    return getPrimaryMonitor();
}

#define SAVE_CONFIG_YAML_BASIC(x, y) root[#x].save(windowData.y)

void UImGui::GenericWindow::saveSettings(bool bSaveKeybinds) noexcept
{
    auto* instance = Instance::get();
    std::ofstream fout((instance->initInfo.configDir + "Core/Window.yaml").c_str());
    {
        ryml::Tree tree;

        ryml::NodeRef root = tree.rootref();
        root.set_map();

        SAVE_CONFIG_YAML_BASIC(layout-location, layoutLocation);
        SAVE_CONFIG_YAML_BASIC(load-layout, bLoadLayout);
        SAVE_CONFIG_YAML_BASIC(save-layout, bSaveLayout);
        SAVE_CONFIG_YAML_BASIC(icon, iconLocation);

        // A fullscreen window's size is the monitor's, so the one it goes back to is saved instead
        if (getWindowFullscreen() != UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED)
        {
            const auto restoredSize = getWindowRestoredSize();
            root["width"].save(restoredSize.x);
            root["height"].save(restoredSize.y);
        }
        else
        {
            // Since we multiply by content scale when creating the window...
            const auto contentScale = getWindowContentScale();
            root["width"].save(windowSizeS.x / contentScale.x);
            root["height"].save(windowSizeS.y / contentScale.y);
        }

        if (windowData.fullscreen >= 0 && windowData.fullscreen < UIMGUI_WINDOW_FULLSCREEN_MODE_COUNT)
            root["fullscreen"].save(fullscreenModeNames[windowData.fullscreen]);
        else
            root["fullscreen"].save(fullscreenModeNames[UIMGUI_WINDOW_FULLSCREEN_MODE_WINDOWED]);
        SAVE_CONFIG_YAML_BASIC(monitor, monitorName);
        {
            auto videoMode = root["video-mode"];
            videoMode.set_seq(ryml::FLOW_SL);
            videoMode.append_child().save(windowData.videoMode.width);
            videoMode.append_child().save(windowData.videoMode.height);
            videoMode.append_child().save(windowData.videoMode.refreshRate);
        }
        SAVE_CONFIG_YAML_BASIC(window-name, name);
        SAVE_CONFIG_YAML_BASIC(resizeable, bResizeable);
        SAVE_CONFIG_YAML_BASIC(transparent-surface, bSurfaceTransparent);
        SAVE_CONFIG_YAML_BASIC(hidden, bHidden);
        SAVE_CONFIG_YAML_BASIC(focused, bFocused);
        SAVE_CONFIG_YAML_BASIC(size-limits, sizeLimits);
        SAVE_CONFIG_YAML_BASIC(aspect-ratio-size-limit, aspectRatioSizeLimit);
        SAVE_CONFIG_YAML_BASIC(decorated, bDecorated);
        SAVE_CONFIG_YAML_BASIC(maximised, bMaximised);

        fout << tree;
        fout.close();
    }

    if (bSaveKeybinds)
    {
        ryml::Tree tree;

        ryml::NodeRef root = tree.rootref();
        root.set_map();

        auto bindings = root["bindings"];
        bindings.set_seq();

        for (auto& a : inputActionList)
        {
            auto child = bindings.append_child();
            child.set_map();
            child["key"].save(a.name);

            auto val = child["val"];
            val.set_seq(ryml::FLOW_SL);

            for (const auto& f : a.keyCodes)
            {
                // Sanitise keys that vary in function between platforms
                // Defines are needed to prevent compilation errors
                //
                // The converted value goes into a local instead of back through the reference: this loop used to write the
                // internal representations straight into the live inputActionList, so a single saveSettings(true) left the
                // running application matching bindings against codes that the callbacks never produce - every affected
                // binding silently stopped responding until the next start, where openConfig() converts them back.
                uint64_t out = f;
                switch (f)
                {
#ifdef __APPLE__
                case Keys_LeftControl:
                        out = Keys_LeftControl_InternalRepr;
                        break;
                case Keys_RightControl:
                        out = Keys_RightControl_InternalRepr;
                        break;
                case Keys_LeftControlCmd:
                        out = Keys_LeftControlCommand_InternalRepr;
                        break;
                case Keys_RightControlCmd:
                        out = Keys_RightControlCommand_InternalRepr;
                        break;
#endif
#ifndef __APPLE__
                case Keys_LeftSuper:
                        out = Keys_LeftSuper_InternalRepr;
                        break;
                case Keys_RightSuper:
                        out = Keys_RightSuper_InternalRepr;
                        break;
#endif
                default:
                        break;
                }
                val.append_child().save(out);
            }
        }

        fout = std::ofstream((instance->initInfo.configDir + "Core/Keybindings.yaml").c_str());
        fout << tree;
        fout.close();
    }
}

#define OPEN_CONFIG_GET_YAML_BASIC(x, y) if (keyValid(root[#x])) root[#x].load(&windowData.y)

void UImGui::GenericWindow::openConfig() noexcept
{
    const auto* instance = Instance::get();
    auto string = Utility::loadFileToString(instance->initInfo.configDir + "Core/Window.yaml");

    c4::yml::Tree tree;
    ryml::NodeRef root;

    if (string.empty())
    {
        Logger::log("Couldn't open the Window.yaml config file, please fix this error before shipping for production! Starting with default settings!", ULOG_LOG_TYPE_ERROR);
        goto skip_window_config;
    }

    tree = ryml::parse_in_arena(string.c_str());
    if (tree.empty())
    {
        Logger::log("Couldn't parse the Window.yaml config file. Please fix this error before shipping for production! Starting with default settings!", ULOG_LOG_TYPE_ERROR);
        goto skip_window_config;
    }
    root = tree.rootref();

    {
        auto width = root["width"];
        auto height = root["height"];

        if (keyValid(width) && keyValid(height))
        {
            width.load(&windowSizeS.x);
            height.load(&windowSizeS.y);
        }
    }

    OPEN_CONFIG_GET_YAML_BASIC(icon, iconLocation);
    OPEN_CONFIG_GET_YAML_BASIC(layout-location, layoutLocation);
    OPEN_CONFIG_GET_YAML_BASIC(load-layout, bLoadLayout);
    OPEN_CONFIG_GET_YAML_BASIC(save-layout, bSaveLayout);
    OPEN_CONFIG_GET_YAML_BASIC(monitor, monitorName);
    {
        const auto mode = root.find_child("fullscreen");
        if (keyValid(mode) && mode.has_val())
        {
            const auto value = mode.val();
            bool bFound = false;
            for (int i = 0; i < UIMGUI_WINDOW_FULLSCREEN_MODE_COUNT; i++)
            {
                if (value == ryml::to_csubstr(fullscreenModeNames[i]))
                {
                    windowData.fullscreen = CAST(WindowFullscreenMode, i);
                    bFound = true;
                    break;
                }
            }

            if (!bFound)
                Logger::log("Unknown fullscreen value in Window.yaml, expected windowed, borderless or exclusive. Value: ", ULOG_LOG_TYPE_WARNING, FString(value.data(), value.size()));
        }

        const auto videoMode = root.find_child("video-mode");
        if (keyValid(videoMode) && videoMode.is_seq() && videoMode.num_children() == 3)
        {
            videoMode.child(0).load(&windowData.videoMode.width);
            videoMode.child(1).load(&windowData.videoMode.height);
            videoMode.child(2).load(&windowData.videoMode.refreshRate);
        }
    }
    OPEN_CONFIG_GET_YAML_BASIC(window-name, name);
    OPEN_CONFIG_GET_YAML_BASIC(resizeable, bResizeable);
    OPEN_CONFIG_GET_YAML_BASIC(transparent-surface, bSurfaceTransparent);
    OPEN_CONFIG_GET_YAML_BASIC(hidden, bHidden);
    OPEN_CONFIG_GET_YAML_BASIC(focused, bFocused);
    OPEN_CONFIG_GET_YAML_BASIC(size-limits, sizeLimits);
    OPEN_CONFIG_GET_YAML_BASIC(aspect-ratio-size-limit, aspectRatioSizeLimit);
    OPEN_CONFIG_GET_YAML_BASIC(decorated, bDecorated);
    OPEN_CONFIG_GET_YAML_BASIC(maximised, bMaximised);
skip_window_config:

    string = Utility::loadFileToString(instance->initInfo.configDir + "Core/Keybindings.yaml");
    if (string.empty())
    {
        Logger::log("Couldn't open the Keybindings.yaml config file! Please fix this error before shipping for production! Starting with default settings!", ULOG_LOG_TYPE_ERROR);
        return;
    }

    tree = ryml::parse_in_arena(string.c_str());
    if (tree.empty())
    {
        Logger::log("Couldn't parse the Keybindings.yaml config file! Please fix this error before shipping for production! Starting with default settings!", ULOG_LOG_TYPE_ERROR);
        return;
    }
    root = tree.rootref();

    auto binds = root["bindings"];
    if (keyValid(binds) && binds.is_seq())
    {
        for (const auto& a : binds.children())
        {
            InputAction action;
            // find_child, not operator[] - the const operator[] aborts through the rapidyaml callback when the child
            // doesn't exist, so it cannot be guarded after the fact. find_child returns an invalid ref instead, which
            // is what keyValid is able to reject.
            const auto key = a.find_child("key");
            const auto val = a.find_child("val");
            if (!keyValid(key) || !keyValid(val))
            {
                Logger::log("Skipping a malformed entry in the Keybindings.yaml config file - every binding needs both a 'key' and a 'val' field!", ULOG_LOG_TYPE_WARNING);
                continue;
            }
            key.load(&action.name);
            val.load(&action.keyCodes);

            // Sanitise keys that vary in function between platforms
            for (auto& f : action.keyCodes)
            {
                switch (f)
                {
                case Keys_LeftControl_InternalRepr:
                    f = Keys_LeftControl;
                    break;
                case Keys_RightControl_InternalRepr:
                    f = Keys_RightControl;
                    break;
                case Keys_LeftControlCommand_InternalRepr:
                    f = Keys_LeftControlCmd;
                    break;
                case Keys_RightControlCommand_InternalRepr:
                    f = Keys_RightControlCmd;
                    break;
                case Keys_LeftSuper_InternalRepr:
                    f = Keys_LeftSuper;
                    break;
                case Keys_RightSuper_InternalRepr:
                    f = Keys_RightSuper;
                    break;
                default:
                    break;
                }
            }
            inputActionList.push_back(action);
        }
    }
}
