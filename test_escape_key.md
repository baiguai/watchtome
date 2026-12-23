# Escape Key Test for Command Palette

## Changes Made

Updated `src/main.cpp` in the `DrawCommandPalette` function to handle the Escape key press.

### Before:
```cpp
if (ImGui::BeginPopupModal("Command Palette", &app.showCommandPalette, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
    bool submitted = ImGui::InputText("##cmd", app.commandQuery, sizeof(app.commandQuery),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
```

### After:
```cpp
if (ImGui::BeginPopupModal("Command Palette", &app.showCommandPalette, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
    // Handle Escape key to close the palette
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        app.showCommandPalette = false;
    }
    bool submitted = ImGui::InputText("##cmd", app.commandQuery, sizeof(app.commandQuery),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
```

## How It Works

1. When the command palette is open and focused
2. If the user presses the Escape key (`ImGuiKey_Escape`)
3. The `app.showCommandPalette` flag is set to `false`, closing the dialog
4. This matches the behavior of other windows in the application (e.g., Keybindings window)

## Testing Instructions

1. Run the application: `./build/bin/WatchTome`
2. Press `Ctrl+/` to open the command palette
3. Press `Escape` key - the command palette should close immediately
4. Verify that other functionality remains intact (navigation with arrow keys, Enter to execute commands)

## Consistency with Application Design

The implementation follows the same pattern used in the Keybindings window:
```cpp
if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
    app.showKeybindings = false;
}
```

This ensures consistent user experience across all modal dialogs in the application.
