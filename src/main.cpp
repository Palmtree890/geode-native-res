// Native Fullscreen (Wine/Proton/Hyprland)
//
// Why GD looks grainy / doesn't fit on Linux:
//   GD's fullscreen (GLFW) calls ChangeDisplaySettingsExW to switch the
//   display to the resolution picked in GD's settings. Under Wine/Proton that
//   mode switch is emulated: the game renders at the requested size and Wine
//   stretches it to the real monitor. Result: blurry/grainy image, and on a
//   monitor with a different aspect ratio (e.g. 3440x1440) a picture that
//   doesn't fit. Whether it happens depends on which mode GD asks for at that
//   launch, which is why it's "sometimes".
//
// Fix:
//   1. Hook ChangeDisplaySettingsExW / ChangeDisplaySettingsW and report
//      success without changing anything. GLFW then reads back the current
//      (native) mode and sizes the fullscreen window to it, so the game
//      renders 1:1 at native resolution.
//   2. While GD is fullscreen, every ~second make sure the window exactly covers
//      its monitor (the compositor can resize XWayland windows behind the
//      game's back), and fix it on the main thread if it doesn't.
//
// Windowed mode is left alone: GD doesn't change the display mode there, and
// the window fitting only runs while the GD window is actually fullscreen.

#include <Geode/Geode.hpp>
#include <Geode/modify/CCEGLView.hpp>

#include <Windows.h>

using namespace geode::prelude;

// ---------------------------------------------------------------------------
// 1. Block display mode changes
// ---------------------------------------------------------------------------

static void logMode(char const* what, DWORD which) {
    DEVMODEW dm {};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsW(nullptr, which, &dm)) {
        log::info("{}: {}x{} @ {}Hz", what, dm.dmPelsWidth, dm.dmPelsHeight, dm.dmDisplayFrequency);
    }
}

static bool modeDiffersFromNative() {
    DEVMODEW cur {}, reg {};
    cur.dmSize = reg.dmSize = sizeof(DEVMODEW);
    if (!EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &cur)) return false;
    if (!EnumDisplaySettingsW(nullptr, ENUM_REGISTRY_SETTINGS, &reg)) return false;
    return cur.dmPelsWidth != reg.dmPelsWidth || cur.dmPelsHeight != reg.dmPelsHeight;
}

static LONG WINAPI ChangeDisplaySettingsExW_H(
    LPCWSTR deviceName, DEVMODEW* devMode, HWND hwnd, DWORD flags, LPVOID param
) {
    if (!devMode) {
        // A restore back to the native mode is always fine: let it through.
        // (Inside a Geode detour, calling the hooked function calls the original.)
        log::info("Letting display mode restore through");
        return ChangeDisplaySettingsExW(deviceName, nullptr, hwnd, flags, param);
    }
    log::info(
        "Blocked display mode change to {}x{} (staying at native resolution)",
        devMode->dmPelsWidth, devMode->dmPelsHeight
    );
    return DISP_CHANGE_SUCCESSFUL;
}

static LONG WINAPI ChangeDisplaySettingsW_H(DEVMODEW* devMode, DWORD flags) {
    return ChangeDisplaySettingsExW_H(nullptr, devMode, nullptr, flags, nullptr);
}

template <class Detour>
static void hookUser32(char const* name, Detour detour) {
    auto user32 = GetModuleHandleW(L"user32.dll");
    auto addr = user32 ? reinterpret_cast<void*>(GetProcAddress(user32, name)) : nullptr;
    if (!addr) {
        log::error("Could not find user32!{}", name);
        return;
    }
    auto res = Mod::get()->hook(
        addr, detour, fmt::format("user32!{}", name), tulip::hook::TulipConvention::Stdcall
    );
    if (!res) {
        log::error("Failed to hook user32!{}: {}", name, res.unwrapErr());
    }
}

$on_mod(Loaded) {
    if (!Mod::get()->getSettingValue<bool>("block-mode-changes")) {
        log::info("Blocking resolution changes is off");
        return;
    }
    logMode("Native display mode", ENUM_REGISTRY_SETTINGS);
    logMode("Current display mode", ENUM_CURRENT_SETTINGS);
    // If the game already switched resolution before we loaded, undo it.
    if (modeDiffersFromNative()) {
        log::info("Display mode was already changed, restoring native mode");
        ChangeDisplaySettingsExW(nullptr, nullptr, nullptr, 0, nullptr);
    }
    hookUser32("ChangeDisplaySettingsExW", &ChangeDisplaySettingsExW_H);
    hookUser32("ChangeDisplaySettingsW", &ChangeDisplaySettingsW_H);
}

// ---------------------------------------------------------------------------
// 2. Keep the fullscreen window covering its monitor
// ---------------------------------------------------------------------------

static void fitWindowToMonitor(HWND hwnd) {
    HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info { sizeof(MONITORINFO) };
    if (!GetMonitorInfoW(monitor, &info)) return;
    RECT const& m = info.rcMonitor;

    RECT w;
    if (!GetWindowRect(hwnd, &w)) return;

    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    constexpr LONG_PTR frame = WS_CAPTION | WS_THICKFRAME | WS_BORDER | WS_DLGFRAME;

    bool sameRect = w.left == m.left && w.top == m.top && w.right == m.right && w.bottom == m.bottom;
    if (sameRect && !(style & frame)) return;

    log::info(
        "Window was {}x{} at {},{}; fitting to monitor {}x{} at {},{}",
        w.right - w.left, w.bottom - w.top, w.left, w.top,
        m.right - m.left, m.bottom - m.top, m.left, m.top
    );

    if (style & frame) {
        SetWindowLongPtrW(hwnd, GWL_STYLE, (style & ~frame) | WS_POPUP);
    }
    SetWindowPos(
        hwnd, HWND_TOP, m.left, m.top, m.right - m.left, m.bottom - m.top,
        SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_SHOWWINDOW
    );
}

class $modify(NativeFullscreenView, CCEGLView) {
    void swapBuffers() {
        CCEGLView::swapBuffers();

        // Runs on the main thread with the GL context current, so the
        // window owning the current DC is GD's window.
        static int frames = 0;
        if (++frames < 60) return;
        frames = 0;

        if (!Mod::get()->getSettingValue<bool>("keep-fitted")) return;
        // Only touch the window while GD is really fullscreen. In windowed
        // mode the mod stays out of the way completely.
        if (!m_bIsFullscreen) return;

        HWND hwnd = WindowFromDC(wglGetCurrentDC());
        if (!hwnd || IsIconic(hwnd)) return;
        fitWindowToMonitor(hwnd);
    }
};
