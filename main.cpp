#define WLR_USE_UNSTABLE

#include <unistd.h>

#include <hyprland/src/includes.hpp>
#include <sstream>

#define private public
#include <hyprland/src/Compositor.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/config/ConfigManager.hpp>
#include <hyprland/src/config/ConfigValue.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/managers/fullscreen/FullscreenController.hpp>
#undef private

#include <lua.h>
#include <lauxlib.h>

#include <hyprutils/string/VarList.hpp>
using namespace Hyprutils::String;

#include "globals.hpp"

// Do NOT change this function.
APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

//

static bool            g_forceTopLayersVisible = false;

static void setLayerAlpha(const PHLLSREF& ls, float alpha) {
    for (auto& var : ls->alpha().all()) {
        if (var)
            *var = alpha;
    }
}

static bool workspaceIsFullscreen(const PHLWORKSPACE& ws) {
    if (!ws)
        return false;

    auto& fs = Fullscreen::controller();
    return fs->hasFullscreen(ws) && fs->getFullscreenModes(ws).internal == Fullscreen::FSMODE_FULLSCREEN;
}

static void setLayerAboveFullscreen(const PHLLSREF& ls, bool above) {
    if (above)
        ls->m_flags |= Desktop::View::LAYER_FLAG_ABOVE_FULLSCREEN;
    else
        ls->m_flags &= ~Desktop::View::LAYER_FLAG_ABOVE_FULLSCREEN;
}

static bool defaultAboveFullscreen() {
    static auto PALLOWNEWTOPOVERFULLSCREEN = CConfigValue<Config::INTEGER>("layers:allow_new_top_layers_over_existing_fullscreen");
    return *PALLOWNEWTOPOVERFULLSCREEN;
}

static void applyDefaultLayerState(const PHLLSREF& ls, bool workspaceFullscreen) {
    const bool ABOVE = defaultAboveFullscreen();
    setLayerAboveFullscreen(ls, ABOVE);
    setLayerAlpha(ls, workspaceFullscreen && !ABOVE ? 0.f : 1.f);
}

static SDispatchResult showTopLayers(std::string) {
    if (!Desktop::focusState()->monitor() || !Desktop::focusState()->monitor()->m_activeWorkspace) {
        return SDispatchResult{.success = false, .error = "No active monitor or workspace"};
    }

    auto monitor = Desktop::focusState()->monitor();
    if (!monitor) {
        return SDispatchResult{.success = false, .error = "Monitor no longer valid"};
    }

    g_forceTopLayersVisible = true;

    for (const auto& ls : monitor->m_layerSurfaceLayers[2]) {
        setLayerAboveFullscreen(ls, true);
        setLayerAlpha(ls, 1.f);
    }

    g_pHyprRenderer->damageMonitor(monitor);

    return SDispatchResult{};
}

static SDispatchResult hideTopLayers(std::string) {
    if (!Desktop::focusState()->monitor() || !Desktop::focusState()->monitor()->m_activeWorkspace) {
        return SDispatchResult{.success = false, .error = "No active monitor or workspace"};
    }

    auto monitor = Desktop::focusState()->monitor();
    if (!monitor) {
        return SDispatchResult{.success = false, .error = "Monitor no longer valid"};
    }

    g_forceTopLayersVisible = false;

    const auto pWorkspace = monitor->m_activeWorkspace;
    for (const auto& ls : monitor->m_layerSurfaceLayers[2]) {
        setLayerAboveFullscreen(ls, false);
        setLayerAlpha(ls, workspaceIsFullscreen(pWorkspace) ? 0.f : 1.f);
    }

    g_pHyprRenderer->damageMonitor(monitor);

    return SDispatchResult{};
}

static SDispatchResult toggleTopLayers(std::string) {
    if (!Desktop::focusState()->monitor() || !Desktop::focusState()->monitor()->m_activeWorkspace) {
        return SDispatchResult{.success = false, .error = "No active monitor or workspace"};
    }

    auto monitor = Desktop::focusState()->monitor();
    if (!monitor) {
        return SDispatchResult{.success = false, .error = "Monitor no longer valid"};
    }

    g_forceTopLayersVisible = !g_forceTopLayersVisible;

    PHLWORKSPACE pWorkspace = nullptr;

    if (monitor->m_activeSpecialWorkspace) {
        pWorkspace = monitor->m_activeSpecialWorkspace;
    } else {
        pWorkspace = monitor->m_activeWorkspace;
    }

    for (const auto& ls : monitor->m_layerSurfaceLayers[2]) {
        if (g_forceTopLayersVisible) {
            setLayerAboveFullscreen(ls, true);
            setLayerAlpha(ls, 1.f);
        } else {
            setLayerAboveFullscreen(ls, false);
            setLayerAlpha(ls, workspaceIsFullscreen(pWorkspace) ? 0.f : 1.f);
        }
    }

    g_pHyprRenderer->damageMonitor(monitor);
    return SDispatchResult{};
}

static SDispatchResult justToggleTopLayers(std::string) {
    if (!Desktop::focusState()->monitor() || !Desktop::focusState()->monitor()->m_activeWorkspace) {
        return SDispatchResult{.success = false, .error = "No active monitor or workspace"};
    }

    auto monitor = Desktop::focusState()->monitor();
    if (!monitor) {
        return SDispatchResult{.success = false, .error = "Monitor no longer valid"};
    }

    g_forceTopLayersVisible = !g_forceTopLayersVisible;

    for (const auto& ls : monitor->m_layerSurfaceLayers[2]) {
        setLayerAboveFullscreen(ls, g_forceTopLayersVisible);
        setLayerAlpha(ls, g_forceTopLayersVisible ? 1.f : 0.f);
    }

    g_pHyprRenderer->damageMonitor(monitor);
    return SDispatchResult{};
}

static SDispatchResult resetTopLayers(std::string) {
    auto monitor = Desktop::focusState()->monitor();
    if (!monitor)
        return SDispatchResult{.success = false, .error = "Monitor no longer valid"};

    PHLWORKSPACE visibleWorkspace = monitor->m_activeSpecialWorkspace ? monitor->m_activeSpecialWorkspace : monitor->m_activeWorkspace;

    for (const auto& ls : monitor->m_layerSurfaceLayers[2]) {
        applyDefaultLayerState(ls, workspaceIsFullscreen(visibleWorkspace));
    }

    g_forceTopLayersVisible = false; // reset internal state
    g_pHyprRenderer->damageMonitor(monitor);
    return SDispatchResult{};
}

static int luaResult(lua_State* L, const SDispatchResult& result) {
    if (result.success)
        return 0;

    lua_pushstring(L, result.error.empty() ? "plugin function failed" : result.error.c_str());
    return lua_error(L);
}

template <SDispatchResult (*Fn)(std::string)>
static int luaDispatch(lua_State* L) {
    return luaResult(L, Fn(""));
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    const std::string COMPOSITOR_HASH = __hyprland_api_get_hash();
    const std::string CLIENT_HASH     = __hyprland_api_get_client_hash();

    if (COMPOSITOR_HASH != CLIENT_HASH) {
        HyprlandAPI::addNotification(PHANDLE, "[hyprtoplr] Failure in initialization: Version mismatch (headers ver is not equal to running hyprland ver)",
                                     CHyprColor{1.0, 0.2, 0.2, 1.0}, 5000);
        throw std::runtime_error("[hyprtoplr] Version mismatch");
    }

    bool luaOk = true;
    auto addLuaFn = [&luaOk](const std::string& name, PLUGIN_LUA_FN fn) {
        luaOk = HyprlandAPI::addLuaFunction(PHANDLE, "hyprtoplr", name, fn) && luaOk;
    };

    addLuaFn("show", ::luaDispatch<showTopLayers>);
    addLuaFn("hide", ::luaDispatch<hideTopLayers>);
    addLuaFn("toggle", ::luaDispatch<toggleTopLayers>);
    addLuaFn("justtoggle", ::luaDispatch<justToggleTopLayers>);
    addLuaFn("reset", ::luaDispatch<resetTopLayers>);

    if (!luaOk)
        HyprlandAPI::addNotification(PHANDLE, "[hyprtoplr] Lua functions unavailable (is Hyprland using a Lua config?)", CHyprColor{1.0, 0.6, 0.2, 1.0}, 5000);

    return {"hyprtoplr", "A plugin that adds some top layer visibility dispatchers to Hyprland", " subez ", " 1.0 "};
}
