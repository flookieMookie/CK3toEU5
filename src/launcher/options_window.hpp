#ifndef LAUNCHER_OPTIONS_WINDOW_H
#define LAUNCHER_OPTIONS_WINDOW_H

#include <windows.h>

#include <map>
#include <optional>
#include <string>

namespace launcher
{

// Shows the converter's less common options over the launcher's window and waits for the player.
// Returns what they chose, by option key, or nothing if they cancelled. Dark when the launcher is.
[[nodiscard]] std::optional<std::map<std::string, std::string>> ChooseOptions(HWND owner,
    const std::map<std::string, std::string>& chosen,
    HFONT font,
    bool dark);

}  // namespace launcher

#endif  // LAUNCHER_OPTIONS_WINDOW_H
