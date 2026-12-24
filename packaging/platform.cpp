// platform.cpp - small things only the downloadable builds need. It runs before main().
#include <GLFW/glfw3.h>
#ifdef _WIN32
#include <windows.h>
#include <string>

// laptops with two graphics cards: use the fast one
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

// there is no console window, so show start problems in a message box
static void showError(int code, const char* text) {
    if (code != GLFW_API_UNAVAILABLE && code != GLFW_VERSION_UNAVAILABLE && code != GLFW_PLATFORM_ERROR) return;
    static bool shown = false;
    if (shown) return;
    shown = true;
    std::string message = "The game could not start its graphics.\n\nIt needs a graphics card with OpenGL 4.3. "
                          "Updating the graphics driver usually fixes this.\n\nDetails: " + std::string(text);
    MessageBoxA(nullptr, message.c_str(), "Cannot start the game", MB_OK | MB_ICONERROR);
}

// the assets are next to the .exe, so always run from that folder
struct RunFromExeFolder {
    RunFromExeFolder() {
        wchar_t path[32768];
        DWORD length = GetModuleFileNameW(nullptr, path, 32768);
        while (length > 0 && path[length - 1] != L'\\') length--;
        path[length] = 0;
        SetCurrentDirectoryW(path);
        glfwSetErrorCallback(showError);
    }
} runFromExeFolder;
#endif
// on a Mac, GLFW itself moves to the .app's Resources folder, where the assets are
