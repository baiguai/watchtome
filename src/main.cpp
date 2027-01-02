#include "main.hpp"
#include "imgui_internal.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cstdlib>
#include <ctime>
#include <unordered_map>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#else
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif

//!_coderoot=/Source Code

//!_structure=/Project Structure=../


/*!m
    Trim
*/
static std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, b - a + 1);
}
//!

/*!m
    To Lower
*/
static std::string ToLower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}
//!

/*!m
    Contains CI
*/
static bool ContainsCI(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    return ToLower(hay).find(ToLower(needle)) != std::string::npos;
}
//!

/*!
    Theme Def Struct
*/
//>>
struct ThemeDef {
    std::string name;
    bool light;
    ImVec4 bg;
    ImVec4 child;
    ImVec4 frame;
    ImVec4 accent;
    ImVec4 text;
    ImVec4 border;
    float rounding;
};
//<<
//!

/*!
    K Themes Variable
*/
//>>
static std::vector<ThemeDef> kThemes = {
    { "Charcoal",       false, ImVec4(0.08f,0.08f,0.08f,1), ImVec4(0.10f,0.10f,0.10f,1), ImVec4(0.16f,0.16f,0.16f,1), ImVec4(0.55f,0.55f,0.55f,1), ImVec4(0.95f,0.95f,0.95f,1), ImVec4(0.35f,0.35f,0.35f,1), 4.0f },
    { "Terminal",       false, ImVec4(0.00f,0.00f,0.00f,1), ImVec4(0.03f,0.03f,0.03f,1), ImVec4(0.08f,0.08f,0.08f,1), ImVec4(0.50f,0.50f,0.50f,1), ImVec4(1.00f,1.00f,1.00f,1), ImVec4(0.45f,0.45f,0.45f,1), 0.0f },
    { "Midnight Blue",  false, ImVec4(0.05f,0.07f,0.12f,1), ImVec4(0.07f,0.09f,0.15f,1), ImVec4(0.12f,0.15f,0.22f,1), ImVec4(0.30f,0.55f,0.90f,1), ImVec4(0.92f,0.95f,1.00f,1), ImVec4(0.24f,0.34f,0.50f,1), 4.0f },
    { "Obsidian Gold",  false, ImVec4(0.07f,0.07f,0.07f,1), ImVec4(0.10f,0.09f,0.08f,1), ImVec4(0.17f,0.15f,0.12f,1), ImVec4(0.82f,0.64f,0.28f,1), ImVec4(0.97f,0.94f,0.87f,1), ImVec4(0.38f,0.33f,0.24f,1), 3.0f },
    { "Forest Slate",   false, ImVec4(0.06f,0.09f,0.08f,1), ImVec4(0.08f,0.12f,0.10f,1), ImVec4(0.13f,0.19f,0.16f,1), ImVec4(0.40f,0.74f,0.52f,1), ImVec4(0.90f,0.97f,0.92f,1), ImVec4(0.23f,0.36f,0.29f,1), 4.0f },
    { "Burgundy Night", false, ImVec4(0.10f,0.05f,0.07f,1), ImVec4(0.13f,0.07f,0.09f,1), ImVec4(0.21f,0.11f,0.14f,1), ImVec4(0.85f,0.40f,0.52f,1), ImVec4(0.98f,0.92f,0.94f,1), ImVec4(0.40f,0.24f,0.29f,1), 4.0f },
    { "Cobalt Steel",   false, ImVec4(0.07f,0.09f,0.12f,1), ImVec4(0.09f,0.12f,0.16f,1), ImVec4(0.14f,0.19f,0.24f,1), ImVec4(0.28f,0.78f,0.88f,1), ImVec4(0.90f,0.97f,0.99f,1), ImVec4(0.22f,0.35f,0.42f,1), 2.0f },
    { "Sepia Leather",  false, ImVec4(0.10f,0.08f,0.06f,1), ImVec4(0.13f,0.10f,0.08f,1), ImVec4(0.20f,0.16f,0.12f,1), ImVec4(0.80f,0.54f,0.28f,1), ImVec4(0.97f,0.92f,0.85f,1), ImVec4(0.40f,0.32f,0.24f,1), 5.0f },
    { "Violet Dusk",    false, ImVec4(0.08f,0.06f,0.12f,1), ImVec4(0.11f,0.08f,0.16f,1), ImVec4(0.17f,0.13f,0.24f,1), ImVec4(0.68f,0.52f,0.94f,1), ImVec4(0.95f,0.92f,1.00f,1), ImVec4(0.32f,0.25f,0.45f,1), 4.0f },
    { "Graphite Mint",  false, ImVec4(0.07f,0.08f,0.09f,1), ImVec4(0.10f,0.11f,0.12f,1), ImVec4(0.15f,0.17f,0.18f,1), ImVec4(0.38f,0.86f,0.70f,1), ImVec4(0.92f,0.98f,0.96f,1), ImVec4(0.25f,0.36f,0.33f,1), 3.0f },
    { "Parchment",      true,  ImVec4(0.95f,0.93f,0.88f,1), ImVec4(0.98f,0.96f,0.92f,1), ImVec4(0.89f,0.86f,0.79f,1), ImVec4(0.55f,0.38f,0.20f,1), ImVec4(0.14f,0.12f,0.09f,1), ImVec4(0.62f,0.57f,0.48f,1), 4.0f },
    { "Porcelain",      true,  ImVec4(0.94f,0.95f,0.97f,1), ImVec4(0.98f,0.98f,0.99f,1), ImVec4(0.86f,0.89f,0.93f,1), ImVec4(0.22f,0.42f,0.76f,1), ImVec4(0.10f,0.13f,0.18f,1), ImVec4(0.58f,0.63f,0.70f,1), 3.0f },
    { "Ivory Sage",     true,  ImVec4(0.93f,0.96f,0.92f,1), ImVec4(0.97f,0.98f,0.96f,1), ImVec4(0.85f,0.90f,0.84f,1), ImVec4(0.26f,0.50f,0.34f,1), ImVec4(0.12f,0.17f,0.13f,1), ImVec4(0.55f,0.63f,0.56f,1), 4.0f },
};
//<<
//!

/*!
    Variables

    ----
*/
//>>
static int ThemeCount() { return (int)kThemes.size(); }

static const char* kMovementTypes[] = { "Quartz", "Mechanical", "Automatic", "Solar", "Other - Battery" };
static const int kMovementTypeCount = (int)(sizeof(kMovementTypes) / sizeof(kMovementTypes[0]));
//<<
//!

/*!m
    Is Valid Movement Type
*/
static bool IsValidMovementType(const std::string& s) {
    for (int i = 0; i < kMovementTypeCount; ++i)
        if (kMovementTypes[i] == s) return true;
    return false;
}
//!

/*!m
    Is Battery Movement Type
*/
static bool IsBatteryMovementType(const std::string& s) {
    return s == "Quartz" || s == "Other - Battery";
}
//!

/*!m
    Normalize Movement Type
*/
static std::string NormalizeMovementType(const std::string& s) {
    if (IsValidMovementType(s)) return s;
    std::string low = ToLower(s);
    if (ContainsCI(low, "quartz")) return "Quartz";
    if (ContainsCI(low, "solar")) return "Solar";
    if (ContainsCI(low, "automatic") || ContainsCI(low, "auto")) return "Automatic";
    if (ContainsCI(low, "battery")) return "Other - Battery";
    if (ContainsCI(low, "mechanical") || ContainsCI(low, "manual") || ContainsCI(low, "hand-wind")) return "Mechanical";
    return "";
}
//!

/*!m
    Make ID
*/
static std::string MakeId() {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    return std::to_string((long long)now);
}
//!

/*!m
    Get Exe Dir

    ----
*/
//>>
static fs::path GetExeDir() {
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
    if (n > 0) return fs::path(std::string(buf, n)).parent_path();
    return fs::current_path();
#elif defined(__APPLE__)
    uint32_t size = 0;
    if (_NSGetExecutablePath(nullptr, &size) != -1 && size > 0) {
        std::vector<char> path(size);
        if (_NSGetExecutablePath(path.data(), &size) == 0)
            return fs::path(path.data()).parent_path();
    }
    return fs::current_path();
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        return fs::path(buf).parent_path();
    }
    return fs::current_path();
#endif
}
//<<
//!

/*!
    K Base 64 Chars

    ----
*/
//>>
static const std::string kBase64Chars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";
//<<
//!

/*!m
    Base 64 Encode
*/
static std::string Base64Encode(const std::vector<unsigned char>& data) {
    std::string out;
    int val = 0;
    int valb = -6;
    for (unsigned char c : data) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(kBase64Chars[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(kBase64Chars[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}
//!

/*!m
    Base 64 Decode
*/
static std::vector<unsigned char> Base64Decode(const std::string& in) {
    std::vector<int> T(256, -1);
    for (int i = 0; i < 64; i++) T[(unsigned char)kBase64Chars[i]] = i;
    std::vector<unsigned char> out;
    int val = 0, valb = -8;
    for (unsigned char c : in) {
        if (c == '=' || c == '\n' || c == '\r' || c == ' ' || c == '\t') {
            if (c == '=') break;
            continue;
        }
        int d = T[(unsigned char)c];
        if (d == -1) continue;
        val = (val << 6) + d;
        valb += 6;
        if (valb >= 0) {
            out.push_back((unsigned char)((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return out;
}
//!

/*!m
    Read File Bytes
*/
static std::vector<unsigned char> ReadFileBytes(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return {};
    return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
//!

/*!m
    Write File Bytes
*/
static bool WriteFileBytes(const fs::path& p, const std::vector<unsigned char>& data) {
    std::ofstream f(p, std::ios::binary);
    if (!f) return false;
    if (!data.empty()) f.write((const char*)data.data(), (std::streamsize)data.size());
    return (bool)f;
}
//!

/*!m
    Create Texture From Memory
*/
static unsigned int CreateTextureFromMemory(const unsigned char* data, int len, int& outW, int& outH) {
    int w=0,h=0,n=0;
    unsigned char* pixels = stbi_load_from_memory(data, len, &w, &h, &n, 4);
    if (!pixels) return 0;
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);
    outW = w; outH = h;
    return (unsigned int)tex;
}
//!

/*!m
    Free Watch Image Preview
*/
static void FreeWatchImagePreview(AppState& app) {
    if (app.fImagePreviewTexture) {
        GLuint texture = (GLuint)app.fImagePreviewTexture;
        glDeleteTextures(1, &texture);
        app.fImagePreviewTexture = 0;
    }
    app.fImagePreviewWidth = 0;
    app.fImagePreviewHeight = 0;
    app.fImagePreviewSource.clear();
    app.fImagePreviewFailed = false;
}
//!

/*!m
    Update Watch Image Preview
*/
static void UpdateWatchImagePreview(AppState& app) {
    fs::path source;
    if (!app.fImagePath.empty()) source = app.fImagePath;
    else if (!app.fExistingImage.empty()) source = app.dataDir / app.fExistingImage;
    std::string sourceKey = source.empty() ? std::string() : source.lexically_normal().string();
    if (sourceKey == app.fImagePreviewSource) return;

    FreeWatchImagePreview(app);
    app.fImagePreviewSource = sourceKey;
    if (sourceKey.empty()) return;

    std::vector<unsigned char> bytes = ReadFileBytes(source);
    if (bytes.empty()) {
        app.fImagePreviewFailed = true;
        return;
    }
    app.fImagePreviewTexture = CreateTextureFromMemory(bytes.data(), (int)bytes.size(),
        app.fImagePreviewWidth, app.fImagePreviewHeight);
    app.fImagePreviewFailed = (app.fImagePreviewTexture == 0);
}
//!

/*!m
    Free Texture Watch
*/
static void FreeTexture(Watch& w) {
    if (w.texture) {
        GLuint t = (GLuint)w.texture;
        glDeleteTextures(1, &t);
        w.texture = 0;
    }
}
//!

/*!m
    Load Watch Texture
*/
static void LoadWatchTexture(Watch& w, const fs::path& dataDir) {
    FreeTexture(w);
    w.imageWidth = 0; w.imageHeight = 0;
    if (w.imagePath.empty()) return;
    fs::path p = dataDir / w.imagePath;
    std::vector<unsigned char> bytes = ReadFileBytes(p);
    if (bytes.empty()) return;
    w.texture = CreateTextureFromMemory(bytes.data(), (int)bytes.size(), w.imageWidth, w.imageHeight);
}
//!

/*!m
    Free Texture Calibre
*/
static void FreeTexture(Calibre& c) {
    if (c.texture) {
        GLuint t = (GLuint)c.texture;
        glDeleteTextures(1, &t);
        c.texture = 0;
    }
}
//!

/*!m
    Load Calibre Texture
*/
static void LoadCalibreTexture(Calibre& c, const fs::path& dataDir) {
    FreeTexture(c);
    c.imageWidth = 0; c.imageHeight = 0;
    if (c.imagePath.empty()) return;
    fs::path p = dataDir / c.imagePath;
    std::vector<unsigned char> bytes = ReadFileBytes(p);
    if (bytes.empty()) return;
    c.texture = CreateTextureFromMemory(bytes.data(), (int)bytes.size(), c.imageWidth, c.imageHeight);
}
//!

/*!m
    Escape Field
*/
static std::string EscapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}
//!

/*!m
    Unescape Field
*/
static std::string UnescapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[i+1];
            if (n == 'n') { out += '\n'; i++; continue; }
            if (n == 'r') { out += '\r'; i++; continue; }
            if (n == '\\') { out += '\\'; i++; continue; }
        }
        out += s[i];
    }
    return out;
}
//!

/*!m
    Set Status
*/
static void SetStatus(AppState& app, const std::string& msg);
//!

/*!m
    Theme Color String
*/
static std::string ThemeColorString(const ImVec4& c) {
    char buf[96];
    snprintf(buf, sizeof(buf), "%.6f,%.6f,%.6f,%.6f", c.x, c.y, c.z, c.w);
    return buf;
}
//!

static bool ParseThemeColor(const std::string& value, ImVec4& color) {
    float r, g, b, a;
    if (std::sscanf(value.c_str(), "%f,%f,%f,%f", &r, &g, &b, &a) != 4 ||
        !std::isfinite(r) || !std::isfinite(g) || !std::isfinite(b) || !std::isfinite(a)) return false;
    color = ImVec4(std::clamp(r, 0.0f, 1.0f), std::clamp(g, 0.0f, 1.0f),
        std::clamp(b, 0.0f, 1.0f), std::clamp(a, 0.0f, 1.0f));
    return true;
}

static bool SaveThemes(AppState& app) {
    std::error_code ec;
    fs::create_directories(app.dataDir, ec);
    std::ofstream f(app.themesPath, std::ios::binary);
    if (!f) { SetStatus(app, "Failed to save themes configuration."); return false; }
    for (const ThemeDef& t : kThemes) {
        f << "THEME\n";
        f << "name=" << EscapeField(t.name) << "\n";
        f << "light=" << (t.light ? 1 : 0) << "\n";
        f << "bg=" << ThemeColorString(t.bg) << "\n";
        f << "child=" << ThemeColorString(t.child) << "\n";
        f << "frame=" << ThemeColorString(t.frame) << "\n";
        f << "accent=" << ThemeColorString(t.accent) << "\n";
        f << "text=" << ThemeColorString(t.text) << "\n";
        f << "border=" << ThemeColorString(t.border) << "\n";
        f << "rounding=" << t.rounding << "\n";
        f << "ENDTHEME\n";
    }
    return (bool)f;
}

static void LoadThemes(AppState& app) {
    std::ifstream f(app.themesPath, std::ios::binary);
    if (!f) { SaveThemes(app); return; }

    std::vector<ThemeDef> loaded;
    ThemeDef theme{};
    bool inTheme = false;
    bool gotName = false, gotLight = false, gotBg = false, gotChild = false, gotFrame = false;
    bool gotAccent = false, gotText = false, gotBorder = false, gotRounding = false;
    auto resetTheme = [&]() {
        theme = ThemeDef{};
        gotName = gotLight = gotBg = gotChild = gotFrame = false;
        gotAccent = gotText = gotBorder = gotRounding = false;
    };
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == "THEME") { resetTheme(); inTheme = true; continue; }
        if (line == "ENDTHEME") {
            if (inTheme && gotName && gotLight && gotBg && gotChild && gotFrame && gotAccent && gotText && gotBorder && gotRounding &&
                !Trim(theme.name).empty() && loaded.size() < 256) loaded.push_back(theme);
            inTheme = false;
            continue;
        }
        if (!inTheme) continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        if (key == "name") { theme.name = UnescapeField(value); gotName = true; }
        else if (key == "light") { theme.light = value == "1"; gotLight = true; }
        else if (key == "bg") gotBg = ParseThemeColor(value, theme.bg);
        else if (key == "child") gotChild = ParseThemeColor(value, theme.child);
        else if (key == "frame") gotFrame = ParseThemeColor(value, theme.frame);
        else if (key == "accent") gotAccent = ParseThemeColor(value, theme.accent);
        else if (key == "text") gotText = ParseThemeColor(value, theme.text);
        else if (key == "border") gotBorder = ParseThemeColor(value, theme.border);
        else if (key == "rounding") {
            char* end = nullptr;
            float v = std::strtof(value.c_str(), &end);
            if (end != value.c_str() && *end == '\0' && std::isfinite(v)) {
                theme.rounding = std::clamp(v, 0.0f, 12.0f);
                gotRounding = true;
            }
        }
    }
    if (!loaded.empty()) kThemes = std::move(loaded);
    else SaveThemes(app);
}

static void FocusPaletteSectionChild(AppState& app, const char* section);

static void SetStatus(AppState& app, const std::string& msg) {
    app.statusMessage = msg;
    app.statusTime = 4.0f;
}

static void RequestFocus(AppState& app, const char* windowId) {
    app.focusWindow = windowId;
}

static void SetFocusedPanel(AppState& app, const char* name) {
    if (!app.showCommandPalette && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
        app.focusedPanel = name;
}

static void ApplyPendingFocus(AppState& app, const char* windowId) {
    if (app.showCommandPalette) return;
    if (app.focusWindow == windowId) {
        ImGui::SetNextWindowFocus();
        app.focusWindow.clear();
    }
}

static void SaveCollection(AppState& app) {
    std::error_code ec;
    fs::create_directories(app.dataDir, ec);
    fs::create_directories(app.imagesDir, ec);
    std::ofstream f(app.dbPath, std::ios::binary);
    if (!f) { SetStatus(app, "Failed to save collection."); return; }
    for (auto& w : app.watches) {
        f << "WATCH\n";
        f << "id=" << EscapeField(w.id) << "\n";
        f << "brand=" << EscapeField(w.brand) << "\n";
        f << "model=" << EscapeField(w.model) << "\n";
        f << "reference=" << EscapeField(w.reference) << "\n";
        f << "paidPrice=" << w.paidPrice << "\n";
        f << "wishlist=" << (w.wishlist ? 1 : 0) << "\n";
        f << "purchaseDate=" << EscapeField(w.purchaseDate) << "\n";
        f << "resalePrice=" << w.resalePrice << "\n";
        f << "style=" << EscapeField(w.style) << "\n";
        f << "movement=" << EscapeField(w.movement) << "\n";
        f << "caliber=" << EscapeField(w.caliber) << "\n";
        f << "caliberId=" << EscapeField(w.caliberId) << "\n";
        f << "battery=" << EscapeField(w.battery) << "\n";
        f << "caseSize=" << EscapeField(w.caseSize) << "\n";
        f << "caseHeight=" << EscapeField(w.caseHeight) << "\n";
        f << "lugToLug=" << EscapeField(w.lugToLug) << "\n";
        f << "lugWidth=" << EscapeField(w.lugWidth) << "\n";
        f << "crystal=" << EscapeField(w.crystal) << "\n";
        f << "waterResistance=" << EscapeField(w.waterResistance) << "\n";
        f << "serviceDate=" << EscapeField(w.serviceDate) << "\n";
        f << "batteryDate=" << EscapeField(w.batteryDate) << "\n";
        f << "notes=" << EscapeField(w.notes) << "\n";
        f << "image=" << EscapeField(w.imagePath) << "\n";
        // embed image bytes as base64 so the data file contains the images
        if (!w.imagePath.empty()) {
            std::vector<unsigned char> bytes = ReadFileBytes(app.dataDir / w.imagePath);
            if (!bytes.empty()) {
                f << "imageData=" << Base64Encode(bytes) << "\n";
            }
        }
        f << "ENDWATCH\n";
    }
    for (auto& j : app.journal) {
        if (j.watchIds.empty() && j.notes.empty()) continue;
        f << "JOURNAL\n";
        f << "date=" << EscapeField(j.date) << "\n";
        for (auto& id : j.watchIds) f << "watch=" << EscapeField(id) << "\n";
        f << "notes=" << EscapeField(j.notes) << "\n";
        f << "ENDJOURNAL\n";
    }
    for (auto& r : app.readings) {
        f << "READING\n";
        f << "id=" << EscapeField(r.id) << "\n";
        f << "watch=" << EscapeField(r.watchId) << "\n";
        f << "date=" << EscapeField(r.date) << "\n";
        f << "accuracy=" << r.accuracy << "\n";
        f << "beatError=" << r.beatError << "\n";
        f << "amplitude=" << r.amplitude << "\n";
        f << "ENDREADING\n";
    }
    for (auto& p : app.priceEntries) {
        f << "PRICE\n";
        f << "id=" << EscapeField(p.id) << "\n";
        f << "watch=" << EscapeField(p.watchId) << "\n";
        f << "date=" << EscapeField(p.date) << "\n";
        f << "price=" << p.price << "\n";
        f << "source=" << EscapeField(p.source) << "\n";
        f << "ENDPRICE\n";
    }
    for (auto& c : app.calibres) {
        f << "CALIBRE\n";
        f << "id=" << EscapeField(c.id) << "\n";
        f << "name=" << EscapeField(c.name) << "\n";
        f << "manufacturer=" << EscapeField(c.manufacturer) << "\n";
        f << "movementType=" << EscapeField(c.movementType) << "\n";
        f << "aliases=" << EscapeField(c.aliases) << "\n";
        f << "origin=" << EscapeField(c.origin) << "\n";
        f << "productionYears=" << EscapeField(c.productionYears) << "\n";
        f << "diameter=" << EscapeField(c.diameter) << "\n";
        f << "height=" << EscapeField(c.height) << "\n";
        f << "jewels=" << EscapeField(c.jewels) << "\n";
        f << "frequency=" << EscapeField(c.frequency) << "\n";
        f << "accuracy=" << EscapeField(c.accuracy) << "\n";
        f << "liftAngle=" << EscapeField(c.liftAngle) << "\n";
        f << "powerReserve=" << EscapeField(c.powerReserve) << "\n";
        f << "winding=" << EscapeField(c.winding) << "\n";
        f << "escapement=" << EscapeField(c.escapement) << "\n";
        f << "complications=" << EscapeField(c.complications) << "\n";
        f << "features=" << EscapeField(c.features) << "\n";
        f << "battery=" << EscapeField(c.battery) << "\n";
        f << "serviceInterval=" << EscapeField(c.serviceInterval) << "\n";
        f << "extraSpecs=" << EscapeField(c.extraSpecs) << "\n";
        f << "notes=" << EscapeField(c.notes) << "\n";
        f << "image=" << EscapeField(c.imagePath) << "\n";
        if (!c.imagePath.empty()) {
            std::vector<unsigned char> bytes = ReadFileBytes(app.dataDir / c.imagePath);
            if (!bytes.empty()) {
                f << "imageData=" << Base64Encode(bytes) << "\n";
            }
        }
        f << "ENDCALIBRE\n";
    }
    f << "UISTATE\n";
    f << "collection=" << (app.showCollection ? 1 : 0) << "\n";
    f << "journal=" << (app.showJournal ? 1 : 0) << "\n";
    f << "keybindings=" << (app.showKeybindings ? 1 : 0) << "\n";
    f << "movementHealth=" << (app.showMovementHealth ? 1 : 0) << "\n";
    f << "watchDatabase=" << (app.showWatchDatabase ? 1 : 0) << "\n";
    f << "calibreDatabase=" << (app.showCalibreDatabase ? 1 : 0) << "\n";
    f << "collectionTrends=" << (app.showCollectionTrends ? 1 : 0) << "\n";
    f << "collectionValue=" << (app.showCollectionValue ? 1 : 0) << "\n";
    f << "marketTrends=" << (app.showMarketTrends ? 1 : 0) << "\n";
    f << "timeSetter=" << (app.showTimeSetter ? 1 : 0) << "\n";
    f << "theme=" << app.activeTheme << "\n";
    f << "journalCalWidth=" << (int)app.journalCalWidth << "\n";
    f << "collectionWatchesWidth=" << (int)app.collectionWatchesWidth << "\n";
    f << "ENDUISTATE\n";
}

static void LoadCollection(AppState& app) {
    for (auto& w : app.watches) FreeTexture(w);
    for (auto& c : app.calibres) FreeTexture(c);
    app.watches.clear();
    app.calibres.clear();
    app.journal.clear();
    app.readings.clear();
    app.priceEntries.clear();
    std::ifstream f(app.dbPath, std::ios::binary);
    if (!f) return;
    std::string line;
    Watch cur;
    JournalEntry je;
    MovementReading mr;
    PriceEntry pe;
    Calibre cc;
    bool inWatch = false;
    bool inJournal = false;
    bool inReading = false;
    bool inPrice = false;
    bool inCalibre = false;
    bool inUiState = false;
    std::string imageDataB64;
    std::string calImageDataB64;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == "WATCH") { cur = Watch(); inWatch = true; inJournal = false; inReading = false; inPrice = false; inCalibre = false; imageDataB64.clear(); continue; }
        if (line == "ENDWATCH") {
            if (inWatch) {
                if (!imageDataB64.empty()) {
                    auto bytes = Base64Decode(imageDataB64);
                    if (!cur.imagePath.empty()) {
                        fs::path imgPath = app.dataDir / cur.imagePath;
                        std::error_code ec;
                        fs::create_directories(imgPath.parent_path(), ec);
                        if (!fs::exists(imgPath)) WriteFileBytes(imgPath, bytes);
                    } else {
                        std::string fname = "img_" + (cur.id.empty() ? MakeId() : cur.id) + ".bin";
                        cur.imagePath = std::string("images/") + fname;
                        std::error_code ec;
                        fs::create_directories(app.imagesDir, ec);
                        WriteFileBytes(app.dataDir / cur.imagePath, bytes);
                    }
                }
                if (!IsValidMovementType(cur.movement) && !cur.batteryDate.empty() && cur.serviceDate.empty())
                    cur.movement = "Quartz";
                app.watches.push_back(cur);
            }
            inWatch = false;
            continue;
        }
        if (line == "UISTATE") { inUiState = true; inWatch = false; inJournal = false; inReading = false; inPrice = false; inCalibre = false; continue; }
        if (line == "ENDUISTATE") { inUiState = false; continue; }
        if (line == "JOURNAL") { je = JournalEntry(); inJournal = true; inWatch = false; inReading = false; inPrice = false; inCalibre = false; continue; }
        if (line == "ENDJOURNAL") {
            if (inJournal && !je.date.empty()) app.journal.push_back(je);
            inJournal = false;
            continue;
        }
        if (line == "READING") { mr = MovementReading(); inReading = true; inWatch = false; inJournal = false; inPrice = false; inCalibre = false; continue; }
        if (line == "ENDREADING") {
            if (inReading && !mr.watchId.empty() && !mr.date.empty()) app.readings.push_back(mr);
            inReading = false;
            continue;
        }
        if (line == "PRICE") { pe = PriceEntry(); inPrice = true; inWatch = false; inJournal = false; inReading = false; inCalibre = false; continue; }
        if (line == "ENDPRICE") {
            if (inPrice && !pe.watchId.empty() && !pe.date.empty()) app.priceEntries.push_back(pe);
            inPrice = false;
            continue;
        }
        if (line == "CALIBRE") { cc = Calibre(); inCalibre = true; inWatch = false; inJournal = false; inReading = false; inPrice = false; calImageDataB64.clear(); continue; }
        if (line == "ENDCALIBRE") {
            if (inCalibre) {
                if (!calImageDataB64.empty()) {
                    auto bytes = Base64Decode(calImageDataB64);
                    if (!cc.imagePath.empty()) {
                        fs::path imgPath = app.dataDir / cc.imagePath;
                        std::error_code ec;
                        fs::create_directories(imgPath.parent_path(), ec);
                        if (!fs::exists(imgPath)) WriteFileBytes(imgPath, bytes);
                    } else {
                        std::string fname = "cal_" + (cc.id.empty() ? MakeId() : cc.id) + ".img";
                        cc.imagePath = std::string("images/") + fname;
                        std::error_code ec;
                        fs::create_directories(app.imagesDir, ec);
                        WriteFileBytes(app.dataDir / cc.imagePath, bytes);
                    }
                }
                if (!IsValidMovementType(cc.movementType))
                    cc.movementType = NormalizeMovementType(cc.movementType);
                if (cc.id.empty()) cc.id = MakeId();
                app.calibres.push_back(cc);
            }
            inCalibre = false;
            continue;
        }
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string val = UnescapeField(line.substr(eq + 1));
        if (inWatch) {
            if (key == "id") cur.id = val;
            else if (key == "brand") cur.brand = val;
            else if (key == "model") cur.model = val;
            else if (key == "reference") cur.reference = val;
            else if (key == "paidPrice") {
                double v = std::strtod(val.c_str(), nullptr);
                if (std::isfinite(v) && v >= 0.0) cur.paidPrice = v;
            }
            else if (key == "resalePrice") {
                double v = std::strtod(val.c_str(), nullptr);
                if (std::isfinite(v) && v >= 0.0) cur.resalePrice = v;
            }
            else if (key == "wishlist") cur.wishlist = (val == "1");
            else if (key == "purchaseDate") cur.purchaseDate = val;
            else if (key == "style") cur.style = val;
            else if (key == "movement") {
                cur.movement = NormalizeMovementType(val);
                if (cur.movement.empty()) cur.movement = val;
            }
            else if (key == "caliber") cur.caliber = val;
            else if (key == "caliberId") cur.caliberId = val;
            else if (key == "battery") cur.battery = val;
            else if (key == "caseSize") cur.caseSize = val;
            else if (key == "caseHeight") cur.caseHeight = val;
            else if (key == "lugToLug") cur.lugToLug = val;
            else if (key == "lugWidth") cur.lugWidth = val;
            else if (key == "crystal") cur.crystal = val;
            else if (key == "waterResistance") cur.waterResistance = val;
            else if (key == "serviceDate") cur.serviceDate = val;
            else if (key == "batteryDate") cur.batteryDate = val;
            else if (key == "notes") cur.notes = val;
            else if (key == "image") cur.imagePath = val;
            else if (key == "imageData") imageDataB64 = line.substr(eq + 1); // raw base64, no unescape
        } else if (inJournal) {
            if (key == "date") je.date = val;
            else if (key == "watch") je.watchIds.push_back(val);
            else if (key == "notes") je.notes = val;
        } else if (inReading) {
            if (key == "id") mr.id = val;
            else if (key == "watch") mr.watchId = val;
            else if (key == "date") mr.date = val;
            else if (key == "accuracy") mr.accuracy = std::strtod(val.c_str(), nullptr);
            else if (key == "beatError") mr.beatError = std::strtod(val.c_str(), nullptr);
            else if (key == "amplitude") mr.amplitude = std::strtod(val.c_str(), nullptr);
        } else if (inPrice) {
            if (key == "id") pe.id = val;
            else if (key == "watch") pe.watchId = val;
            else if (key == "date") pe.date = val;
            else if (key == "price") pe.price = std::strtod(val.c_str(), nullptr);
            else if (key == "source") pe.source = val;
        } else if (inCalibre) {
            if (key == "id") cc.id = val;
            else if (key == "name") cc.name = val;
            else if (key == "manufacturer") cc.manufacturer = val;
            else if (key == "movementType") cc.movementType = val;
            else if (key == "aliases") cc.aliases = val;
            else if (key == "origin") cc.origin = val;
            else if (key == "productionYears") cc.productionYears = val;
            else if (key == "diameter") cc.diameter = val;
            else if (key == "height") cc.height = val;
            else if (key == "jewels") cc.jewels = val;
            else if (key == "frequency") cc.frequency = val;
            else if (key == "accuracy") cc.accuracy = val;
            else if (key == "liftAngle") cc.liftAngle = val;
            else if (key == "powerReserve") cc.powerReserve = val;
            else if (key == "winding") cc.winding = val;
            else if (key == "escapement") cc.escapement = val;
            else if (key == "complications") cc.complications = val;
            else if (key == "features") cc.features = val;
            else if (key == "battery") cc.battery = val;
            else if (key == "serviceInterval") cc.serviceInterval = val;
            else if (key == "extraSpecs") cc.extraSpecs = val;
            else if (key == "notes") cc.notes = val;
            else if (key == "image") cc.imagePath = val;
            else if (key == "imageData") calImageDataB64 = line.substr(eq + 1);
        } else if (inUiState) {
            bool on = (val == "1");
            if (key == "collection") app.showCollection = on;
            else if (key == "journal") app.showJournal = on;
            else if (key == "keybindings") app.showKeybindings = on;
            else if (key == "movementHealth") app.showMovementHealth = on;
            else if (key == "watchDatabase") app.showWatchDatabase = on;
            else if (key == "calibreDatabase") app.showCalibreDatabase = on;
            else if (key == "collectionTrends") app.showCollectionTrends = on;
            else if (key == "collectionValue") app.showCollectionValue = on;
            else if (key == "marketTrends") app.showMarketTrends = on;
            else if (key == "timeSetter") app.showTimeSetter = on;
            else if (key == "journalCalWidth") {
                int v = std::atoi(val.c_str());
                if (v >= 200 && v <= 2000) app.journalCalWidth = (float)v;
            }
            else if (key == "collectionWatchesWidth") {
                int v = std::atoi(val.c_str());
                if (v >= 160 && v <= 2000) app.collectionWatchesWidth = (float)v;
            }
            else if (key == "theme") {
                int v = std::atoi(val.c_str());
                if (v >= 0 && v < ThemeCount()) app.activeTheme = v;
            }
        }
    }
    for (auto& c : app.calibres) LoadCalibreTexture(c, app.dataDir);
    for (auto& w : app.watches) {
        LoadWatchTexture(w, app.dataDir);
        if (!w.caliberId.empty()) {
            bool found = false;
            for (const auto& c : app.calibres) {
                if (c.id == w.caliberId) { w.caliber = c.name; found = true; break; }
            }
            if (!found) w.caliberId.clear();
        }
    }
}

static bool IsImageExt(const fs::path& p) {
    std::string ext = ToLower(p.extension().string());
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".gif" || ext == ".tga" || ext == ".webp";
}

static void RefreshFileDialog(AppState& app) {
    app.fileDialogEntries.clear();
    std::error_code ec;
    if (app.fileDialogDir.empty()) app.fileDialogDir = fs::current_path();
    fs::path dir = app.fileDialogDir;
    if (!fs::exists(dir, ec)) dir = fs::current_path();
    app.fileDialogDir = fs::weakly_canonical(dir, ec);
    if (ec) { app.fileDialogDir = dir; ec.clear(); }

    std::vector<fs::directory_entry> dirs, files;
    for (auto it = fs::directory_iterator(app.fileDialogDir, fs::directory_options::skip_permission_denied, ec);
         it != fs::directory_iterator(); it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        const auto& e = *it;
        std::error_code ec2;
        bool isDir = e.is_directory(ec2);
        if (ec2) continue;
        if (isDir) {
            std::string name = e.path().filename().string();
            if (!name.empty() && name[0] == '.') continue; // hide dot dirs
            dirs.push_back(e);
        } else {
            std::string name = e.path().filename().string();
            if (!name.empty() && name[0] == '.') continue;
            if (app.fileDialogShowAll || IsImageExt(e.path())) files.push_back(e);
        }
    }
    auto cmp = [](const fs::directory_entry& a, const fs::directory_entry& b){
        return ToLower(a.path().filename().string()) < ToLower(b.path().filename().string());
    };
    std::sort(dirs.begin(), dirs.end(), cmp);
    std::sort(files.begin(), files.end(), cmp);
    app.fileDialogEntries.clear();
    for (auto& d : dirs) app.fileDialogEntries.push_back(d);
    for (auto& f : files) app.fileDialogEntries.push_back(f);
    app.fileDialogSelection = 0;
    snprintf(app.fileDialogPathBuf, sizeof(app.fileDialogPathBuf), "%s", app.fileDialogDir.string().c_str());
}

static void OpenFileDialog(AppState& app, int target = 0) {
    app.fileDialogTarget = target;
    app.showFileDialog = true;
    app.fileDialogFocusList = true;
    RequestFocus(app, "Select Image##filedialog");
    const char* curPathBuf = (target == 1) ? app.fCalImagePathBuf : app.fImagePathBuf;
    if (!curPathBuf[0]) {
        // default to home or cwd
        const char* home = getenv("HOME");
#ifdef _WIN32
        if (!home) home = getenv("USERPROFILE");
#endif
        app.fileDialogDir = home ? fs::path(home) : fs::current_path();
    } else {
        fs::path p = fs::path(curPathBuf);
        std::error_code ec;
        if (fs::is_directory(p, ec)) app.fileDialogDir = p;
        else if (p.has_parent_path()) app.fileDialogDir = p.parent_path();
        else app.fileDialogDir = fs::current_path();
    }
    app.fileDialogSelected.clear();
    RefreshFileDialog(app);
}

static Watch* FindWatch(AppState& app, const std::string& id) {
    for (auto& w : app.watches) if (w.id == id) return &w;
    return nullptr;
}

static JournalEntry* FindJournalEntry(AppState& app, const std::string& date) {
    for (auto& j : app.journal) if (j.date == date) return &j;
    return nullptr;
}

static JournalEntry& GetOrCreateJournalEntry(AppState& app, const std::string& date) {
    JournalEntry* e = FindJournalEntry(app, date);
    if (e) return *e;
    JournalEntry j; j.date = date;
    app.journal.push_back(j);
    return app.journal.back();
}

static std::string DateKey(int y, int m, int d) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
    return std::string(buf);
}

static int DaysInMonth(int y, int m) {
    if (m == 2) {
        bool leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
        return leap ? 29 : 28;
    }
    if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
    return 31;
}

// 0=Sunday..6=Saturday
static int DayOfWeek(int y, int m, int d) {
    static int t[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    if (m < 3) y -= 1;
    return (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
}

static const char* MonthName(int m) {
    static const char* names[] = {"", "January","February","March","April","May","June","July","August","September","October","November","December"};
    if (m < 1 || m > 12) return "";
    return names[m];
}

static bool ParseDouble(const char* text, double& out) {
    const char* s = text;
    while (*s == ' ' || *s == '\t') ++s;
    if (*s == '\0') return false;
    char* end = nullptr;
    double v = std::strtod(s, &end);
    if (end == s) return false;
    while (*end == ' ' || *end == '\t') ++end;
    if (*end != '\0') return false;
    if (!std::isfinite(v)) return false;
    out = v;
    return true;
}

static void ClearForm(AppState& app) {
    memset(app.fBrand, 0, sizeof(app.fBrand));
    memset(app.fModel, 0, sizeof(app.fModel));
    memset(app.fReference, 0, sizeof(app.fReference));
    memset(app.fPaidPrice, 0, sizeof(app.fPaidPrice));
    app.fWishlist = false;
    memset(app.fPurchaseDate, 0, sizeof(app.fPurchaseDate));
    memset(app.fResalePrice, 0, sizeof(app.fResalePrice));
    memset(app.fStyle, 0, sizeof(app.fStyle));
    memset(app.fMovementType, 0, sizeof(app.fMovementType));
    memset(app.fCaliber, 0, sizeof(app.fCaliber));
    app.fCaliberId.clear();
    memset(app.fBattery, 0, sizeof(app.fBattery));
    memset(app.fCaseSize, 0, sizeof(app.fCaseSize));
    memset(app.fCaseHeight, 0, sizeof(app.fCaseHeight));
    memset(app.fLugToLug, 0, sizeof(app.fLugToLug));
    memset(app.fLugWidth, 0, sizeof(app.fLugWidth));
    memset(app.fCrystal, 0, sizeof(app.fCrystal));
    memset(app.fWaterResistance, 0, sizeof(app.fWaterResistance));
    memset(app.fServiceDate, 0, sizeof(app.fServiceDate));
    memset(app.fBatteryDate, 0, sizeof(app.fBatteryDate));
    memset(app.fNotes, 0, sizeof(app.fNotes));
    memset(app.fImagePathBuf, 0, sizeof(app.fImagePathBuf));
    app.fImagePath.clear();
    app.fExistingImage.clear();
    FreeWatchImagePreview(app);
    app.editing = false;
    app.editingIndex = -1;
}

// Close an open popup by window name even when its owning window returns early.
// Leaving a modal on ImGui's OpenPopupStack without rendering it blocks mouse hover on all windows.
static void ClosePopupByNameIfOpen(const char* name) {
    ImGuiContext& g = *GImGui;
    for (int i = g.OpenPopupStack.Size - 1; i >= 0; --i) {
        ImGuiWindow* w = g.OpenPopupStack[i].Window;
        if (w && strcmp(w->Name, name) == 0) {
            ImGui::ClosePopupToLevel(i, true);
            return;
        }
    }
}

// Prevent an Enter/Space keypress consumed as a form hotkey from also activating the
// currently keyboard-focused button later in the same frame.
static void ConsumeNavActivation() {
    ImGuiContext& g = *GImGui;
    g.NavActivateId = 0;
    g.NavActivateDownId = 0;
    g.NavActivatePressedId = 0;
    g.NavActivateFlags = ImGuiActivateFlags_None;
}

static void OpenAddWatch(AppState& app) {
    ClearForm(app);
    app.showAddWatch = true;
    app.showCalibrePicker = false;
    app.formFocusBrand = true;
    RequestFocus(app, "AddWatch");
}

static void OpenEditWatch(AppState& app, int idx) {
    if (idx < 0 || idx >= (int)app.watches.size()) {
        SetStatus(app, "No watch selected to edit.");
        return;
    }
    const Watch& w = app.watches[idx];
    ClearForm(app);
    app.editing = true;
    app.editingIndex = idx;
    app.showCalibrePicker = false;
    snprintf(app.fBrand, sizeof(app.fBrand), "%s", w.brand.c_str());
    snprintf(app.fModel, sizeof(app.fModel), "%s", w.model.c_str());
    snprintf(app.fReference, sizeof(app.fReference), "%s", w.reference.c_str());
    if (w.paidPrice > 0.0) snprintf(app.fPaidPrice, sizeof(app.fPaidPrice), "%.2f", w.paidPrice);
    app.fWishlist = w.wishlist;
    snprintf(app.fPurchaseDate, sizeof(app.fPurchaseDate), "%s", w.purchaseDate.c_str());
    if (w.resalePrice > 0.0) snprintf(app.fResalePrice, sizeof(app.fResalePrice), "%.2f", w.resalePrice);
    snprintf(app.fStyle, sizeof(app.fStyle), "%s", w.style.c_str());
    if (IsValidMovementType(w.movement))
        snprintf(app.fMovementType, sizeof(app.fMovementType), "%s", w.movement.c_str());
    snprintf(app.fCaliber, sizeof(app.fCaliber), "%s", w.caliber.c_str());
    app.fCaliberId = w.caliberId;
    snprintf(app.fBattery, sizeof(app.fBattery), "%s", w.battery.c_str());
    snprintf(app.fCaseSize, sizeof(app.fCaseSize), "%s", w.caseSize.c_str());
    snprintf(app.fCaseHeight, sizeof(app.fCaseHeight), "%s", w.caseHeight.c_str());
    snprintf(app.fLugToLug, sizeof(app.fLugToLug), "%s", w.lugToLug.c_str());
    snprintf(app.fLugWidth, sizeof(app.fLugWidth), "%s", w.lugWidth.c_str());
    snprintf(app.fCrystal, sizeof(app.fCrystal), "%s", w.crystal.c_str());
    snprintf(app.fWaterResistance, sizeof(app.fWaterResistance), "%s", w.waterResistance.c_str());
    snprintf(app.fServiceDate, sizeof(app.fServiceDate), "%s", w.serviceDate.c_str());
    snprintf(app.fBatteryDate, sizeof(app.fBatteryDate), "%s", w.batteryDate.c_str());
    snprintf(app.fNotes, sizeof(app.fNotes), "%s", w.notes.c_str());
    app.fExistingImage = w.imagePath;
    app.showAddWatch = true;
    app.formFocusBrand = true;
    RequestFocus(app, "AddWatch");
}

static std::string CopyImageToData(AppState& app, const std::string& srcPath, const std::string& id) {
    if (srcPath.empty()) return "";
    std::error_code ec;
    fs::path src(srcPath);
    if (!fs::exists(src, ec)) return "";
    std::string ext = src.extension().string();
    if (ext.empty()) ext = ".img";
    // sanitize extension
    for (auto& c : ext) c = (char)std::tolower((unsigned char)c);
    std::string rel = std::string("images/") + id + ext;
    fs::path dst = app.dataDir / rel;
    fs::create_directories(dst.parent_path(), ec);
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
    if (ec) return "";
    return rel;
}

static Calibre* FindCalibre(AppState& app, const std::string& id) {
    if (id.empty()) return nullptr;
    for (auto& c : app.calibres) if (c.id == id) return &c;
    return nullptr;
}

static int FindCalibreIndex(const AppState& app, const std::string& id) {
    if (id.empty()) return -1;
    for (int i = 0; i < (int)app.calibres.size(); ++i)
        if (app.calibres[i].id == id) return i;
    return -1;
}

static std::string CalibreTitle(const Calibre& c) {
    return c.name.empty() ? "(unnamed calibre)" : c.name;
}

static std::string CalibreListLabel(const Calibre& c) {
    std::string s = CalibreTitle(c);
    if (!c.manufacturer.empty()) s += " - " + c.manufacturer;
    if (!c.movementType.empty()) s += " [" + c.movementType + "]";
    return s;
}

static bool CalibreMatches(const Calibre& c, const std::string& q) {
    if (q.empty()) return true;
    std::string hay = c.name + " " + c.manufacturer + " " + c.movementType + " " + c.aliases + " "
        + c.origin + " " + c.productionYears + " " + c.diameter + " " + c.height + " " + c.jewels + " "
        + c.frequency + " " + c.accuracy + " " + c.liftAngle + " " + c.powerReserve + " " + c.winding + " "
        + c.escapement + " " + c.complications + " " + c.features + " " + c.battery + " "
        + c.serviceInterval + " " + c.extraSpecs + " " + c.notes;
    return ContainsCI(hay, q);
}

static std::vector<int> FilteredCalibreIndices(const AppState& app, const std::string& filter, int typeFilter) {
    std::vector<int> out;
    for (int i = 0; i < (int)app.calibres.size(); ++i) {
        const Calibre& c = app.calibres[i];
        if (typeFilter > 0 && typeFilter <= kMovementTypeCount && c.movementType != kMovementTypes[typeFilter - 1]) continue;
        if (!CalibreMatches(c, filter)) continue;
        out.push_back(i);
    }
    std::sort(out.begin(), out.end(), [&](int a, int b) {
        std::string na = ToLower(app.calibres[a].name), nb = ToLower(app.calibres[b].name);
        if (na != nb) return na < nb;
        std::string ma = ToLower(app.calibres[a].manufacturer), mb = ToLower(app.calibres[b].manufacturer);
        if (ma != mb) return ma < mb;
        return a < b;
    });
    return out;
}

static void ClearCalibreForm(AppState& app) {
    memset(app.fCalName, 0, sizeof(app.fCalName));
    memset(app.fCalManufacturer, 0, sizeof(app.fCalManufacturer));
    memset(app.fCalMovementType, 0, sizeof(app.fCalMovementType));
    snprintf(app.fCalMovementType, sizeof(app.fCalMovementType), "%s", "Automatic");
    memset(app.fCalAliases, 0, sizeof(app.fCalAliases));
    memset(app.fCalOrigin, 0, sizeof(app.fCalOrigin));
    memset(app.fCalProductionYears, 0, sizeof(app.fCalProductionYears));
    memset(app.fCalDiameter, 0, sizeof(app.fCalDiameter));
    memset(app.fCalHeight, 0, sizeof(app.fCalHeight));
    memset(app.fCalJewels, 0, sizeof(app.fCalJewels));
    memset(app.fCalFrequency, 0, sizeof(app.fCalFrequency));
    memset(app.fCalAccuracy, 0, sizeof(app.fCalAccuracy));
    memset(app.fCalLiftAngle, 0, sizeof(app.fCalLiftAngle));
    memset(app.fCalPowerReserve, 0, sizeof(app.fCalPowerReserve));
    memset(app.fCalWinding, 0, sizeof(app.fCalWinding));
    memset(app.fCalEscapement, 0, sizeof(app.fCalEscapement));
    memset(app.fCalComplications, 0, sizeof(app.fCalComplications));
    memset(app.fCalFeatures, 0, sizeof(app.fCalFeatures));
    memset(app.fCalBattery, 0, sizeof(app.fCalBattery));
    memset(app.fCalServiceInterval, 0, sizeof(app.fCalServiceInterval));
    memset(app.fCalExtraSpecs, 0, sizeof(app.fCalExtraSpecs));
    memset(app.fCalNotes, 0, sizeof(app.fCalNotes));
    memset(app.fCalImagePathBuf, 0, sizeof(app.fCalImagePathBuf));
    app.fCalImagePath.clear();
    app.fCalExistingImage.clear();
    app.fCalImageCleared = false;
    app.editingCalibre = false;
    app.editingCalibreIndex = -1;
    app.fCalEditingId.clear();
    app.calibreFormFromPicker = false;
    app.calibreFocusName = false;
}

static void OpenAddCalibreForm(AppState& app, const std::string& initialName = "", const std::string& initialType = "") {
    ClearCalibreForm(app);
    if (!initialName.empty()) snprintf(app.fCalName, sizeof(app.fCalName), "%s", initialName.c_str());
    if (IsValidMovementType(initialType))
        snprintf(app.fCalMovementType, sizeof(app.fCalMovementType), "%s", initialType.c_str());
    app.showCalibreForm = true;
    app.calibreFocusName = true;
    RequestFocus(app, "CalibreForm");
}

static void OpenEditCalibreForm(AppState& app, int idx) {
    if (idx < 0 || idx >= (int)app.calibres.size()) {
        SetStatus(app, "No calibre selected to edit.");
        return;
    }
    const Calibre& c = app.calibres[idx];
    ClearCalibreForm(app);
    app.editingCalibre = true;
    app.editingCalibreIndex = idx;
    app.fCalEditingId = c.id;
    std::string mtype = IsValidMovementType(c.movementType) ? c.movementType : std::string("Automatic");
    snprintf(app.fCalName, sizeof(app.fCalName), "%s", c.name.c_str());
    snprintf(app.fCalManufacturer, sizeof(app.fCalManufacturer), "%s", c.manufacturer.c_str());
    snprintf(app.fCalMovementType, sizeof(app.fCalMovementType), "%s", mtype.c_str());
    snprintf(app.fCalAliases, sizeof(app.fCalAliases), "%s", c.aliases.c_str());
    snprintf(app.fCalOrigin, sizeof(app.fCalOrigin), "%s", c.origin.c_str());
    snprintf(app.fCalProductionYears, sizeof(app.fCalProductionYears), "%s", c.productionYears.c_str());
    snprintf(app.fCalDiameter, sizeof(app.fCalDiameter), "%s", c.diameter.c_str());
    snprintf(app.fCalHeight, sizeof(app.fCalHeight), "%s", c.height.c_str());
    snprintf(app.fCalJewels, sizeof(app.fCalJewels), "%s", c.jewels.c_str());
    snprintf(app.fCalFrequency, sizeof(app.fCalFrequency), "%s", c.frequency.c_str());
    snprintf(app.fCalAccuracy, sizeof(app.fCalAccuracy), "%s", c.accuracy.c_str());
    snprintf(app.fCalLiftAngle, sizeof(app.fCalLiftAngle), "%s", c.liftAngle.c_str());
    snprintf(app.fCalPowerReserve, sizeof(app.fCalPowerReserve), "%s", c.powerReserve.c_str());
    snprintf(app.fCalWinding, sizeof(app.fCalWinding), "%s", c.winding.c_str());
    snprintf(app.fCalEscapement, sizeof(app.fCalEscapement), "%s", c.escapement.c_str());
    snprintf(app.fCalComplications, sizeof(app.fCalComplications), "%s", c.complications.c_str());
    snprintf(app.fCalFeatures, sizeof(app.fCalFeatures), "%s", c.features.c_str());
    snprintf(app.fCalBattery, sizeof(app.fCalBattery), "%s", c.battery.c_str());
    snprintf(app.fCalServiceInterval, sizeof(app.fCalServiceInterval), "%s", c.serviceInterval.c_str());
    snprintf(app.fCalExtraSpecs, sizeof(app.fCalExtraSpecs), "%s", c.extraSpecs.c_str());
    snprintf(app.fCalNotes, sizeof(app.fCalNotes), "%s", c.notes.c_str());
    app.fCalExistingImage = c.imagePath;
    app.showCalibreForm = true;
    app.calibreFocusName = true;
    RequestFocus(app, "CalibreForm");
}

static void ApplyCalibreToWatchForm(AppState& app, int calibreIndex) {
    if (calibreIndex < 0 || calibreIndex >= (int)app.calibres.size()) return;
    const Calibre& c = app.calibres[calibreIndex];
    snprintf(app.fCaliber, sizeof(app.fCaliber), "%s", c.name.c_str());
    app.fCaliberId = c.id;
    if (IsValidMovementType(c.movementType))
        snprintf(app.fMovementType, sizeof(app.fMovementType), "%s", c.movementType.c_str());
    if (!Trim(c.battery).empty() && IsBatteryMovementType(c.movementType))
        snprintf(app.fBattery, sizeof(app.fBattery), "%s", Trim(c.battery).c_str());
}

static void ShowCalibreInDatabase(AppState& app, const std::string& calibreId) {
    app.showCalibreDatabase = true;
    app.selectedCalibreId = calibreId;
    app.calibreFilter[0] = '\0';
    app.calibreTypeFilter = 0;
    RequestFocus(app, "Calibre Database");
}

static void SubmitCalibreForm(AppState& app) {
    if (!app.showCalibreForm) return;
    std::string name = Trim(app.fCalName);
    if (name.empty()) { SetStatus(app, "Caliber name / number is required."); return; }

    int existingIdx = app.fCalEditingId.empty() ? -1 : FindCalibreIndex(app, app.fCalEditingId);
    Calibre c;
    std::string oldImageRel;
    if (existingIdx >= 0) {
        c = app.calibres[existingIdx];
        oldImageRel = c.imagePath;
        c.texture = 0;
        c.imageWidth = 0;
        c.imageHeight = 0;
    } else {
        c.id = MakeId();
    }
    c.name = name;
    c.manufacturer = Trim(app.fCalManufacturer);
    c.movementType = Trim(app.fCalMovementType);
    if (!IsValidMovementType(c.movementType)) c.movementType.clear();
    c.aliases = Trim(app.fCalAliases);
    c.origin = Trim(app.fCalOrigin);
    c.productionYears = Trim(app.fCalProductionYears);
    c.diameter = Trim(app.fCalDiameter);
    c.height = Trim(app.fCalHeight);
    c.jewels = Trim(app.fCalJewels);
    c.frequency = Trim(app.fCalFrequency);
    c.accuracy = Trim(app.fCalAccuracy);
    c.liftAngle = Trim(app.fCalLiftAngle);
    c.powerReserve = Trim(app.fCalPowerReserve);
    c.winding = Trim(app.fCalWinding);
    c.escapement = Trim(app.fCalEscapement);
    c.complications = Trim(app.fCalComplications);
    c.features = Trim(app.fCalFeatures);
    c.battery = Trim(app.fCalBattery);
    c.serviceInterval = Trim(app.fCalServiceInterval);
    c.extraSpecs = Trim(app.fCalExtraSpecs);
    c.notes = Trim(app.fCalNotes);

    if (app.fCalImageCleared) {
        c.imagePath.clear();
    } else if (!app.fCalImagePath.empty()) {
        std::string rel = CopyImageToData(app, app.fCalImagePath, "cal_" + c.id);
        if (rel.empty()) { SetStatus(app, "Failed to copy calibre image."); return; }
        c.imagePath = rel;
    } else {
        c.imagePath = app.fCalExistingImage;
    }

    int savedIdx = -1;
    if (existingIdx >= 0) {
        savedIdx = existingIdx;
        FreeTexture(app.calibres[savedIdx]);
        app.calibres[savedIdx] = c;
        SetStatus(app, "Calibre updated.");
    } else {
        app.calibres.push_back(c);
        savedIdx = (int)app.calibres.size() - 1;
        SetStatus(app, "Calibre added.");
    }
    LoadCalibreTexture(app.calibres[savedIdx], app.dataDir);

    // Remove superseded or cleared image file if no other calibre uses it
    if (!oldImageRel.empty() && oldImageRel != c.imagePath) {
        bool stillUsed = false;
        for (const auto& other : app.calibres)
            if (other.imagePath == oldImageRel) { stillUsed = true; break; }
        if (!stillUsed) { std::error_code ec; fs::remove(app.dataDir / oldImageRel, ec); }
    }

    // Keep watches linked to this calibre in sync with its (possibly renamed) designation
    for (auto& w : app.watches) {
        if (w.caliberId == c.id) w.caliber = c.name;
    }

    app.selectedCalibreId = c.id;
    bool fromPicker = app.calibreFormFromPicker;
    app.calibreFormFromPicker = false;
    SaveCollection(app);
    app.showCalibreForm = false;
    ClearCalibreForm(app);

    if (fromPicker && app.showAddWatch) {
        ApplyCalibreToWatchForm(app, savedIdx);
        RequestFocus(app, "AddWatch");
        SetStatus(app, "Added and selected calibre: " + c.name);
    } else if (app.showCalibreDatabase) {
        RequestFocus(app, "Calibre Database");
    }
}

static void DeleteCalibre(AppState& app, int idx) {
    if (idx < 0 || idx >= (int)app.calibres.size()) return;
    Calibre removed = app.calibres[idx];
    int affected = 0;
    for (auto& w : app.watches) {
        if (w.caliberId == removed.id) {
            // Keep the watch's caliber text as an ad-hoc value so no data is lost
            if (w.caliber.empty()) w.caliber = removed.name;
            w.caliberId.clear();
            affected++;
        }
    }
    FreeTexture(app.calibres[idx]);
    app.calibres.erase(app.calibres.begin() + idx);
    if (app.selectedCalibreId == removed.id) app.selectedCalibreId.clear();
    if (!removed.imagePath.empty()) {
        bool stillUsed = false;
        for (const auto& other : app.calibres)
            if (other.imagePath == removed.imagePath) { stillUsed = true; break; }
        if (!stillUsed) { std::error_code ec; fs::remove(app.dataDir / removed.imagePath, ec); }
    }
    SaveCollection(app);
    SetStatus(app, affected > 0
        ? "Calibre deleted. " + std::to_string(affected) + " watch(es) now use ad-hoc caliber text."
        : "Calibre deleted.");
}

static void ShiftCalibreSelection(AppState& app, int delta) {
    std::vector<int> filtered = FilteredCalibreIndices(app, Trim(app.calibreFilter), app.calibreTypeFilter);
    if (filtered.empty()) return;
    int pos = -1;
    for (int i = 0; i < (int)filtered.size(); ++i)
        if (app.calibres[filtered[i]].id == app.selectedCalibreId) { pos = i; break; }
    if (pos < 0) pos = 0;
    else pos = (pos + delta + (int)filtered.size()) % (int)filtered.size();
    app.selectedCalibreId = app.calibres[filtered[pos]].id;
}

static void SaveWatchForm(AppState& app) {
    std::string brand = Trim(app.fBrand);
    std::string model = Trim(app.fModel);
    if (brand.empty() && model.empty()) {
        SetStatus(app, "Brand or model is required.");
        return;
    }
    Watch w;
    if (app.editing && app.editingIndex >= 0 && app.editingIndex < (int)app.watches.size()) {
        w = app.watches[app.editingIndex];
    } else {
        w.id = MakeId();
    }
    w.brand = brand;
    w.model = model;
    w.reference = Trim(app.fReference);
    w.wishlist = app.fWishlist;
    w.purchaseDate = Trim(app.fPurchaseDate);
    std::string paidPriceText = Trim(app.fPaidPrice);
    if (!paidPriceText.empty()) {
        if (!ParseDouble(paidPriceText.c_str(), w.paidPrice) || w.paidPrice < 0.0) {
            SetStatus(app, "Enter a valid non-negative paid price.");
            return;
        }
    } else {
        w.paidPrice = 0.0;
    }
    std::string resalePriceText = Trim(app.fResalePrice);
    if (!resalePriceText.empty()) {
        if (!ParseDouble(resalePriceText.c_str(), w.resalePrice) || w.resalePrice < 0.0) {
            SetStatus(app, "Enter a valid non-negative resale price.");
            return;
        }
    } else {
        w.resalePrice = 0.0;
    }
    w.style = Trim(app.fStyle);
    std::string movementType = Trim(app.fMovementType);
    if (IsValidMovementType(movementType)) w.movement = movementType;
    Calibre* linkedCal = FindCalibre(app, app.fCaliberId);
    if (linkedCal) {
        w.caliber = linkedCal->name;
        w.caliberId = linkedCal->id;
    } else {
        w.caliber = Trim(app.fCaliber);
        w.caliberId.clear();
    }
    w.caseSize = Trim(app.fCaseSize);
    w.caseHeight = Trim(app.fCaseHeight);
    w.lugToLug = Trim(app.fLugToLug);
    w.lugWidth = Trim(app.fLugWidth);
    w.crystal = Trim(app.fCrystal);
    w.waterResistance = Trim(app.fWaterResistance);
    if (IsBatteryMovementType(w.movement)) {
        w.battery = Trim(app.fBattery);
        w.batteryDate = Trim(app.fBatteryDate);
        w.serviceDate.clear();
    } else {
        w.battery.clear();
        w.batteryDate.clear();
        w.serviceDate = Trim(app.fServiceDate);
    }
    w.notes = Trim(app.fNotes);

    if (!app.fImagePath.empty()) {
        std::string rel = CopyImageToData(app, app.fImagePath, w.id);
        if (!rel.empty()) w.imagePath = rel;
        else { SetStatus(app, "Failed to copy image."); return; }
    } else if (!app.fExistingImage.empty()) {
        w.imagePath = app.fExistingImage;
    }

    if (app.editing && app.editingIndex >= 0 && app.editingIndex < (int)app.watches.size()) {
        FreeTexture(app.watches[app.editingIndex]);
        app.watches[app.editingIndex] = w;
        LoadWatchTexture(app.watches[app.editingIndex], app.dataDir);
        app.selectedIndex = app.editingIndex;
        SetStatus(app, "Watch updated.");
    } else {
        app.watches.push_back(w);
        LoadWatchTexture(app.watches.back(), app.dataDir);
        app.selectedIndex = (int)app.watches.size() - 1;
        SetStatus(app, "Watch added.");
    }
    SaveCollection(app);
    app.showAddWatch = false;
    ClearForm(app);
}

static void DeleteWatch(AppState& app, int idx) {
    if (idx < 0 || idx >= (int)app.watches.size()) return;
    // remove image file
    if (!app.watches[idx].imagePath.empty()) {
        std::error_code ec;
        fs::remove(app.dataDir / app.watches[idx].imagePath, ec);
    }
    std::string deletedId = app.watches[idx].id;
    FreeTexture(app.watches[idx]);
    app.watches.erase(app.watches.begin() + idx);
    if (app.selectedIndex >= (int)app.watches.size()) app.selectedIndex = (int)app.watches.size() - 1;
    app.readings.erase(std::remove_if(app.readings.begin(), app.readings.end(),
        [&](const MovementReading& r) { return r.watchId == deletedId; }), app.readings.end());
    app.priceEntries.erase(std::remove_if(app.priceEntries.begin(), app.priceEntries.end(),
        [&](const PriceEntry& p) { return p.watchId == deletedId; }), app.priceEntries.end());
    if (app.movementWatchId == deletedId) app.movementWatchId.clear();
    if (app.movementFormWatchId == deletedId) app.movementFormWatchId.clear();
    if (app.marketWatchId == deletedId) app.marketWatchId.clear();
    if (app.marketFormWatchId == deletedId) app.marketFormWatchId.clear();
    SaveCollection(app);
    SetStatus(app, "Watch deleted.");
}

static ImVec4 MixColor(const ImVec4& a, const ImVec4& b, float t) {
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

static ImVec4 AlphaColor(const ImVec4& c, float a) {
    return ImVec4(c.x, c.y, c.z, a);
}

static void ApplyTheme(const ThemeDef& t) {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = t.rounding;
    style.FrameRounding = t.rounding * 0.5f;
    style.GrabRounding = t.rounding * 0.5f;
    style.ScrollbarRounding = t.rounding * 0.5f;
    style.TabRounding = t.rounding * 0.5f;
    style.FrameBorderSize = 1.0f;
    style.WindowBorderSize = 1.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = t.text;
    c[ImGuiCol_TextDisabled]         = MixColor(t.text, t.bg, 0.45f);
    c[ImGuiCol_WindowBg]             = t.bg;
    c[ImGuiCol_ChildBg]              = t.child;
    c[ImGuiCol_PopupBg]              = AlphaColor(t.child, 0.98f);
    c[ImGuiCol_Border]               = AlphaColor(t.border, 0.80f);
    c[ImGuiCol_BorderShadow]         = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg]              = t.frame;
    c[ImGuiCol_FrameBgHovered]       = MixColor(t.frame, t.accent, 0.25f);
    c[ImGuiCol_FrameBgActive]        = MixColor(t.frame, t.accent, 0.45f);
    c[ImGuiCol_TitleBg]              = ImVec4(t.bg.x * 0.75f, t.bg.y * 0.75f, t.bg.z * 0.75f, 1.0f);
    c[ImGuiCol_TitleBgActive]        = MixColor(t.child, t.accent, 0.25f);
    c[ImGuiCol_TitleBgCollapsed]     = ImVec4(t.bg.x * 0.50f, t.bg.y * 0.50f, t.bg.z * 0.50f, 1.0f);
    c[ImGuiCol_MenuBarBg]            = t.child;
    c[ImGuiCol_ScrollbarBg]          = ImVec4(t.bg.x * 0.62f, t.bg.y * 0.62f, t.bg.z * 0.62f, 1.0f);
    c[ImGuiCol_ScrollbarGrab]        = t.border;
    c[ImGuiCol_ScrollbarGrabHovered] = MixColor(t.border, t.text, 0.30f);
    c[ImGuiCol_ScrollbarGrabActive]  = MixColor(t.border, t.text, 0.65f);
    c[ImGuiCol_CheckMark]            = t.light ? t.accent : t.text;
    c[ImGuiCol_SliderGrab]           = MixColor(t.border, t.text, 0.53f);
    c[ImGuiCol_SliderGrabActive]     = t.light ? t.accent : t.text;
    c[ImGuiCol_Button]               = MixColor(t.frame, t.accent, 0.15f);
    c[ImGuiCol_ButtonHovered]        = MixColor(t.frame, t.accent, 0.40f);
    c[ImGuiCol_ButtonActive]         = t.accent;
    c[ImGuiCol_Header]               = MixColor(t.frame, t.accent, 0.25f);
    c[ImGuiCol_HeaderHovered]        = MixColor(t.frame, t.accent, 0.50f);
    c[ImGuiCol_HeaderActive]         = t.accent;
    c[ImGuiCol_Separator]            = AlphaColor(t.border, 0.80f);
    c[ImGuiCol_SeparatorHovered]     = MixColor(t.border, t.text, 0.42f);
    c[ImGuiCol_SeparatorActive]      = MixColor(t.border, t.text, 0.74f);
    c[ImGuiCol_ResizeGrip]           = AlphaColor(t.border, 0.40f);
    c[ImGuiCol_ResizeGripHovered]    = AlphaColor(MixColor(t.border, t.text, 0.52f), 0.80f);
    c[ImGuiCol_ResizeGripActive]     = MixColor(t.border, t.text, 0.85f);
    c[ImGuiCol_Tab]                  = t.frame;
    c[ImGuiCol_TabHovered]           = MixColor(t.frame, t.accent, 0.58f);
    c[ImGuiCol_TabSelected]          = MixColor(t.frame, t.accent, 0.37f);
    c[ImGuiCol_TabDimmed]            = t.child;
    c[ImGuiCol_TabDimmedSelected]    = MixColor(t.child, t.accent, 0.25f);
    c[ImGuiCol_DockingPreview]       = AlphaColor(MixColor(t.accent, t.text, 0.50f), 0.40f);
    c[ImGuiCol_DockingEmptyBg]       = ImVec4(t.bg.x * 0.62f, t.bg.y * 0.62f, t.bg.z * 0.62f, 1.0f);
    c[ImGuiCol_TableHeaderBg]        = MixColor(t.frame, t.accent, 0.10f);
    c[ImGuiCol_TableBorderStrong]    = AlphaColor(t.border, 0.80f);
    c[ImGuiCol_TableBorderLight]     = AlphaColor(t.border, 0.55f);
    c[ImGuiCol_TableRowBg]           = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt]        = t.light ? ImVec4(0, 0, 0, 0.04f) : ImVec4(1, 1, 1, 0.03f);
    c[ImGuiCol_TextSelectedBg]       = AlphaColor(t.accent, 0.50f);
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.00f, 0.00f, 0.00f, 0.65f);
}

static std::string WatchLabel(const Watch& w) {
    std::string label = w.brand;
    if (!w.model.empty()) { if (!label.empty()) label += " "; label += w.model; }
    if (label.empty()) label = "(untitled)";
    return label;
}

static std::vector<int> SortedWatchIndicesByLabel(const AppState& app) {
    std::vector<int> out(app.watches.size());
    for (int i = 0; i < (int)out.size(); ++i) out[i] = i;
    std::sort(out.begin(), out.end(), [&](int a, int b) {
        std::string la = ToLower(WatchLabel(app.watches[a]));
        std::string lb = ToLower(WatchLabel(app.watches[b]));
        if (la != lb) return la < lb;
        if (app.watches[a].brand != app.watches[b].brand) return app.watches[a].brand < app.watches[b].brand;
        return a < b;
    });
    return out;
}

static std::vector<std::string> DistinctWatchStyles(const AppState& app) {
    std::vector<std::string> out;
    for (const auto& w : app.watches) {
        if (w.wishlist || w.style.empty()) continue;
        if (std::find(out.begin(), out.end(), w.style) == out.end()) out.push_back(w.style);
    }
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        return ToLower(a) < ToLower(b);
    });
    return out;
}

static bool IsValidDateKey(const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit((unsigned char)s[i])) return false;
    }
    int y = std::atoi(s.substr(0, 4).c_str());
    int m = std::atoi(s.substr(5, 2).c_str());
    int d = std::atoi(s.substr(8, 2).c_str());
    return y >= 1900 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= DaysInMonth(y, m);
}

static double DateToDayNumber(const std::string& date) {
    int y = 0, m = 0, d = 0;
    if (std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return 0.0;
    if (m < 1 || m > 12) m = 1;
    if (d < 1 || d > 31) d = 1;
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (unsigned)(m + (m > 2 ? -3 : 9)) + 2) / 5 + (unsigned)d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (double)(era * 146097 + (int)doe - 719468);
}

static bool ParseCaseSizeMm(const std::string& s, double& outMm) {
    std::string t = Trim(s);
    if (t.empty()) return false;
    // accept "40", "40mm", "40 mm"
    std::string num;
    for (size_t i = 0; i < t.size(); ++i) {
        char c = t[i];
        if ((c >= '0' && c <= '9') || c == '.' || (c == '-' && num.empty())) num += c;
        else if (!num.empty()) break;
    }
    if (num.empty()) return false;
    return ParseDouble(num.c_str(), outMm);
}

static bool IsMovementHealthWatch(const Watch& w) {
    return !w.wishlist && !IsBatteryMovementType(w.movement);
}

static std::vector<int> MovementHealthWatchIndices(const AppState& app) {
    std::vector<int> out;
    for (int i = 0; i < (int)app.watches.size(); ++i)
        if (IsMovementHealthWatch(app.watches[i])) out.push_back(i);
    return out;
}

static int MovementWatchIndex(const AppState& app) {
    for (int i = 0; i < (int)app.watches.size(); ++i)
        if (app.watches[i].id == app.movementWatchId && IsMovementHealthWatch(app.watches[i])) return i;
    return -1;
}

static void EnsureMovementWatch(AppState& app) {
    if (MovementWatchIndex(app) >= 0) return;
    std::vector<int> eligible = MovementHealthWatchIndices(app);
    app.movementWatchId.clear();
    app.movementSelectedReadingId.clear();
    if (eligible.empty()) return;
    if (app.selectedIndex >= 0 && app.selectedIndex < (int)app.watches.size() &&
        IsMovementHealthWatch(app.watches[app.selectedIndex]))
        app.movementWatchId = app.watches[app.selectedIndex].id;
    else
        app.movementWatchId = app.watches[eligible[0]].id;
}

static void SetMovementWatch(AppState& app, const std::string& watchId) {
    Watch* w = FindWatch(app, watchId);
    if (w && IsMovementHealthWatch(*w)) {
        app.movementWatchId = watchId;
        app.movementSelectedReadingId.clear();
    }
}

static void SyncMovementHealthWatchToCollectionSelection(AppState& app) {
    if (!app.showMovementHealth || app.selectedIndex < 0 || app.selectedIndex >= (int)app.watches.size()) return;
    const Watch& selectedWatch = app.watches[app.selectedIndex];
    if (!IsMovementHealthWatch(selectedWatch)) return;
    bool hasMovementHealthData = std::any_of(app.readings.begin(), app.readings.end(), [&](const MovementReading& reading) {
        return reading.watchId == selectedWatch.id;
    });
    if (hasMovementHealthData && app.movementWatchId != selectedWatch.id)
        SetMovementWatch(app, selectedWatch.id);
}

static void ShiftMovementWatch(AppState& app, int delta) {
    std::vector<int> eligible = MovementHealthWatchIndices(app);
    if (eligible.empty()) return;
    EnsureMovementWatch(app);
    int idx = MovementWatchIndex(app);
    int pos = 0;
    for (int i = 0; i < (int)eligible.size(); ++i)
        if (eligible[i] == idx) { pos = i; break; }
    pos = (pos + delta + (int)eligible.size()) % (int)eligible.size();
    SetMovementWatch(app, app.watches[eligible[pos]].id);
}

static std::vector<int> SortedReadingIndices(const AppState& app, const std::string& watchId) {
    std::vector<int> out;
    for (int i = 0; i < (int)app.readings.size(); ++i)
        if (app.readings[i].watchId == watchId) out.push_back(i);
    std::sort(out.begin(), out.end(), [&](int a, int b) {
        const MovementReading& x = app.readings[a];
        const MovementReading& y = app.readings[b];
        if (x.date != y.date) return x.date < y.date;
        return x.id < y.id;
    });
    return out;
}

static int FindReadingIndex(AppState& app, const std::string& id) {
    for (int i = 0; i < (int)app.readings.size(); ++i)
        if (app.readings[i].id == id) return i;
    return -1;
}

static void ClearReadingForm(AppState& app) {
    memset(app.fReadingDate, 0, sizeof(app.fReadingDate));
    memset(app.fReadingAccuracy, 0, sizeof(app.fReadingAccuracy));
    memset(app.fReadingBeatError, 0, sizeof(app.fReadingBeatError));
    memset(app.fReadingAmplitude, 0, sizeof(app.fReadingAmplitude));
    app.editingReading = false;
    app.editingReadingIndex = -1;
    app.movementFormWatchId.clear();
}

static void OpenAddReadingForm(AppState& app, const std::string& watchId) {
    if (MovementHealthWatchIndices(app).empty()) {
        SetStatus(app, "Add a mechanical, automatic, or solar watch first.");
        return;
    }
    std::string target = watchId;
    Watch* w = FindWatch(app, target);
    if (!w || !IsMovementHealthWatch(*w)) {
        EnsureMovementWatch(app);
        target = app.movementWatchId;
    }
    if (MovementWatchIndex(app) < 0) { SetStatus(app, "Choose an eligible watch for this reading."); return; }
    ClearReadingForm(app);
    app.movementFormWatchId = target;
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    snprintf(app.fReadingDate, sizeof(app.fReadingDate), "%s", DateKey(now->tm_year + 1900, now->tm_mon + 1, now->tm_mday).c_str());
    app.showMovementHealth = true;
    app.showMovementReadingForm = true;
    RequestFocus(app, "Movement Health Reading");
}

static void OpenEditReadingForm(AppState& app, const std::string& readingId) {
    int idx = FindReadingIndex(app, readingId);
    if (idx < 0) { SetStatus(app, "No reading selected to edit."); return; }
    const MovementReading& r = app.readings[idx];
    ClearReadingForm(app);
    app.editingReading = true;
    app.editingReadingIndex = idx;
    app.movementFormWatchId = r.watchId;
    snprintf(app.fReadingDate, sizeof(app.fReadingDate), "%s", r.date.c_str());
    snprintf(app.fReadingAccuracy, sizeof(app.fReadingAccuracy), "%.3f", r.accuracy);
    snprintf(app.fReadingBeatError, sizeof(app.fReadingBeatError), "%.3f", r.beatError);
    snprintf(app.fReadingAmplitude, sizeof(app.fReadingAmplitude), "%.1f", r.amplitude);
    app.showMovementHealth = true;
    app.showMovementReadingForm = true;
    RequestFocus(app, "Movement Health Reading");
}

static void SubmitReadingForm(AppState& app) {
    if (!app.showMovementReadingForm) return;
    Watch* formWatch = FindWatch(app, app.movementFormWatchId);
    if (!formWatch || !IsMovementHealthWatch(*formWatch)) { SetStatus(app, "Choose an eligible watch for this reading."); return; }
    std::string date = Trim(app.fReadingDate);
    if (!IsValidDateKey(date)) { SetStatus(app, "Enter a valid date as YYYY-MM-DD."); return; }
    double accuracy = 0.0, beatError = 0.0, amplitude = 0.0;
    if (!ParseDouble(app.fReadingAccuracy, accuracy)) { SetStatus(app, "Enter a numeric accuracy (s/day)."); return; }
    if (!ParseDouble(app.fReadingBeatError, beatError) || beatError < 0.0) { SetStatus(app, "Enter a non-negative beat error (ms)."); return; }
    if (!ParseDouble(app.fReadingAmplitude, amplitude) || amplitude <= 0.0 || amplitude > 360.0) {
        SetStatus(app, "Enter an amplitude between 0 and 360 degrees.");
        return;
    }
    MovementReading r;
    if (app.editingReading && app.editingReadingIndex >= 0 && app.editingReadingIndex < (int)app.readings.size())
        r = app.readings[app.editingReadingIndex];
    else
        r.id = MakeId();
    r.watchId = app.movementFormWatchId;
    r.date = date;
    r.accuracy = accuracy;
    r.beatError = beatError;
    r.amplitude = amplitude;
    if (app.editingReading && app.editingReadingIndex >= 0 && app.editingReadingIndex < (int)app.readings.size()) {
        app.readings[app.editingReadingIndex] = r;
        SetStatus(app, "Reading updated.");
    } else {
        app.readings.push_back(r);
        SetStatus(app, "Reading added.");
    }
    SetMovementWatch(app, r.watchId);
    app.movementSelectedReadingId = r.id;
    SaveCollection(app);
    app.showMovementReadingForm = false;
    ClearReadingForm(app);
}

static void DeleteReading(AppState& app, const std::string& id) {
    int idx = FindReadingIndex(app, id);
    if (idx < 0) { SetStatus(app, "No reading selected to delete."); return; }
    app.readings.erase(app.readings.begin() + idx);
    if (app.movementSelectedReadingId == id) app.movementSelectedReadingId.clear();
    SaveCollection(app);
    SetStatus(app, "Reading deleted.");
}

static void ShiftMovementReading(AppState& app, int delta) {
    EnsureMovementWatch(app);
    std::vector<int> order = SortedReadingIndices(app, app.movementWatchId);
    if (order.empty()) { app.movementSelectedReadingId.clear(); return; }
    int pos = -1;
    for (int i = 0; i < (int)order.size(); ++i)
        if (app.readings[order[i]].id == app.movementSelectedReadingId) { pos = i; break; }
    if (pos < 0) pos = delta > 0 ? 0 : (int)order.size() - 1;
    else pos = (pos + delta + (int)order.size()) % (int)order.size();
    app.movementSelectedReadingId = app.readings[order[pos]].id;
}

static std::vector<int> SortedPriceIndices(const AppState& app, const std::string& watchId) {
    std::vector<int> out;
    for (int i = 0; i < (int)app.priceEntries.size(); ++i)
        if (app.priceEntries[i].watchId == watchId) out.push_back(i);
    std::sort(out.begin(), out.end(), [&](int a, int b) {
        const PriceEntry& x = app.priceEntries[a];
        const PriceEntry& y = app.priceEntries[b];
        if (x.date != y.date) return x.date < y.date;
        return x.id < y.id;
    });
    return out;
}

static int FindPriceEntryIndex(AppState& app, const std::string& id) {
    for (int i = 0; i < (int)app.priceEntries.size(); ++i)
        if (app.priceEntries[i].id == id) return i;
    return -1;
}

static int MarketWatchIndex(const AppState& app) {
    for (int i = 0; i < (int)app.watches.size(); ++i)
        if (app.watches[i].id == app.marketWatchId) return i;
    return -1;
}

static void EnsureMarketWatch(AppState& app) {
    if (MarketWatchIndex(app) >= 0) return;
    app.marketWatchId.clear();
    app.marketSelectedPriceId.clear();
    if (app.watches.empty()) return;
    if (app.selectedIndex >= 0 && app.selectedIndex < (int)app.watches.size())
        app.marketWatchId = app.watches[app.selectedIndex].id;
    else
        app.marketWatchId = app.watches[0].id;
}

static void SetMarketWatch(AppState& app, const std::string& watchId) {
    if (FindWatch(app, watchId)) {
        app.marketWatchId = watchId;
        app.marketSelectedPriceId.clear();
    }
}

static void ShiftMarketWatch(AppState& app, int delta) {
    if (app.watches.empty()) return;
    EnsureMarketWatch(app);
    int idx = MarketWatchIndex(app);
    if (idx < 0) idx = 0;
    idx = (idx + delta + (int)app.watches.size()) % (int)app.watches.size();
    SetMarketWatch(app, app.watches[idx].id);
}

static void ClearPriceForm(AppState& app) {
    memset(app.fPriceDate, 0, sizeof(app.fPriceDate));
    memset(app.fPriceValue, 0, sizeof(app.fPriceValue));
    memset(app.fPriceSource, 0, sizeof(app.fPriceSource));
    app.editingPriceEntry = false;
    app.editingPriceEntryIndex = -1;
    app.marketFormWatchId.clear();
}

static void OpenAddPriceForm(AppState& app, const std::string& watchId) {
    if (app.watches.empty()) {
        SetStatus(app, "Add a watch to your collection first.");
        return;
    }
    std::string target = watchId;
    if (!FindWatch(app, target)) {
        EnsureMarketWatch(app);
        target = app.marketWatchId;
    }
    if (target.empty()) { SetStatus(app, "Choose a watch for this price entry."); return; }
    ClearPriceForm(app);
    app.marketFormWatchId = target;
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    snprintf(app.fPriceDate, sizeof(app.fPriceDate), "%s", DateKey(now->tm_year + 1900, now->tm_mon + 1, now->tm_mday).c_str());
    app.showMarketTrends = true;
    app.showMarketPriceForm = true;
    RequestFocus(app, "Market Price Entry");
}

static void OpenEditPriceForm(AppState& app, const std::string& priceId) {
    int idx = FindPriceEntryIndex(app, priceId);
    if (idx < 0) { SetStatus(app, "No price entry selected to edit."); return; }
    const PriceEntry& p = app.priceEntries[idx];
    ClearPriceForm(app);
    app.editingPriceEntry = true;
    app.editingPriceEntryIndex = idx;
    app.marketFormWatchId = p.watchId;
    snprintf(app.fPriceDate, sizeof(app.fPriceDate), "%s", p.date.c_str());
    snprintf(app.fPriceValue, sizeof(app.fPriceValue), "%.2f", p.price);
    snprintf(app.fPriceSource, sizeof(app.fPriceSource), "%s", p.source.c_str());
    app.showMarketTrends = true;
    app.showMarketPriceForm = true;
    RequestFocus(app, "Market Price Entry");
}

static void SubmitPriceForm(AppState& app) {
    if (!app.showMarketPriceForm) return;
    Watch* formWatch = FindWatch(app, app.marketFormWatchId);
    if (!formWatch) { SetStatus(app, "Choose a watch for this price entry."); return; }
    std::string date = Trim(app.fPriceDate);
    if (!IsValidDateKey(date)) { SetStatus(app, "Enter a valid date as YYYY-MM-DD."); return; }
    double price = 0.0;
    if (!ParseDouble(app.fPriceValue, price) || price < 0.0) { SetStatus(app, "Enter a valid non-negative price."); return; }
    std::string source = Trim(app.fPriceSource);

    PriceEntry p;
    if (app.editingPriceEntry && app.editingPriceEntryIndex >= 0 && app.editingPriceEntryIndex < (int)app.priceEntries.size())
        p = app.priceEntries[app.editingPriceEntryIndex];
    else
        p.id = MakeId();
    p.watchId = app.marketFormWatchId;
    p.date = date;
    p.price = price;
    p.source = source;

    if (app.editingPriceEntry && app.editingPriceEntryIndex >= 0 && app.editingPriceEntryIndex < (int)app.priceEntries.size()) {
        app.priceEntries[app.editingPriceEntryIndex] = p;
        SetStatus(app, "Price entry updated.");
    } else {
        app.priceEntries.push_back(p);
        SetStatus(app, "Price entry added.");
    }
    SetMarketWatch(app, p.watchId);
    app.marketSelectedPriceId = p.id;
    SaveCollection(app);
    app.showMarketPriceForm = false;
    ClearPriceForm(app);
}

static void DeletePriceEntry(AppState& app, const std::string& id) {
    int idx = FindPriceEntryIndex(app, id);
    if (idx < 0) { SetStatus(app, "No price entry selected to delete."); return; }
    app.priceEntries.erase(app.priceEntries.begin() + idx);
    if (app.marketSelectedPriceId == id) app.marketSelectedPriceId.clear();
    SaveCollection(app);
    SetStatus(app, "Price entry deleted.");
}

static void ShiftMarketPriceSelection(AppState& app, int delta) {
    EnsureMarketWatch(app);
    std::vector<int> order = SortedPriceIndices(app, app.marketWatchId);
    if (order.empty()) { app.marketSelectedPriceId.clear(); return; }
    int pos = -1;
    for (int i = 0; i < (int)order.size(); ++i)
        if (app.priceEntries[order[i]].id == app.marketSelectedPriceId) { pos = i; break; }
    if (pos < 0) pos = delta > 0 ? 0 : (int)order.size() - 1;
    else pos = (pos + delta + (int)order.size()) % (int)order.size();
    app.marketSelectedPriceId = app.priceEntries[order[pos]].id;
}

struct GraphPoint {
    double x = 0.0;
    double y = 0.0;
    std::string date;
};

static void DrawLineGraph(const char* label, const char* unit, const std::vector<GraphPoint>& pts,
                          double xlo, double xhi, bool includeZero, bool showDates) {
    ImVec2 cursor = ImGui::GetCursorScreenPos();
    float availW = ImGui::GetContentRegionAvail().x;
    float h = showDates ? 160.0f : 142.0f;
    float padL = 64.0f, padR = 18.0f, padT = 22.0f, padB = showDates ? 30.0f : 12.0f;
    float plotW = std::max(20.0f, availW - padL - padR);
    float plotH = std::max(20.0f, h - padT - padB);
    ImVec2 p0(cursor.x + padL, cursor.y + padT);
    ImVec2 p1(p0.x + plotW, p0.y + plotH);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddText(ImVec2(cursor.x + 4, cursor.y + 2), IM_COL32(235, 235, 235, 255), label);
    dl->AddRectFilled(p0, p1, IM_COL32(20, 20, 20, 255));
    dl->AddRect(p0, p1, IM_COL32(90, 90, 90, 255));
    ImGui::Dummy(ImVec2(availW, h));

    if (pts.empty()) {
        dl->AddText(ImVec2(p0.x + plotW * 0.5f - 45, p0.y + plotH * 0.5f - 7), IM_COL32(130, 130, 130, 255), "No readings");
        return;
    }

    double lo = pts[0].y, hi = pts[0].y;
    for (const auto& p : pts) { lo = std::min(lo, p.y); hi = std::max(hi, p.y); }
    if (includeZero) { lo = std::min(lo, 0.0); hi = std::max(hi, 0.0); }
    double span = hi - lo;
    if (span < 1e-6) {
        double pad = std::max(1.0, std::abs(hi) * 0.1);
        lo -= pad; hi += pad; span = hi - lo;
    } else {
        double pad = span * 0.12;
        lo -= pad; hi += pad; span = hi - lo;
    }
    if (xhi - xlo < 1e-9) { xlo -= 1.0; xhi += 1.0; }

    auto mapX = [&](double x) { return p0.x + (float)((x - xlo) / (xhi - xlo)) * plotW; };
    auto mapY = [&](double y) { return p1.y - (float)((y - lo) / span) * plotH; };

    char txt[64];
    for (int i = 0; i <= 4; ++i) {
        float t = i / 4.0f;
        float y = p1.y - t * plotH;
        double v = lo + t * span;
        dl->AddLine(ImVec2(p0.x, y), ImVec2(p1.x, y), IM_COL32(48, 48, 48, 255));
        snprintf(txt, sizeof(txt), "%.2f", v);
        dl->AddText(ImVec2(p0.x - 60, y - 7), IM_COL32(155, 155, 155, 255), txt);
    }
    if (includeZero && lo < 0.0 && hi > 0.0) {
        float y = mapY(0.0);
        dl->AddLine(ImVec2(p0.x, y), ImVec2(p1.x, y), IM_COL32(115, 115, 115, 255));
    }

    for (size_t i = 0; i < pts.size(); ++i) {
        float x = mapX(pts[i].x), y = mapY(pts[i].y);
        dl->AddLine(ImVec2(x, p0.y), ImVec2(x, p1.y), IM_COL32(38, 38, 38, 255));
        if (i > 0) {
            float px = mapX(pts[i - 1].x), py = mapY(pts[i - 1].y);
            dl->AddLine(ImVec2(px, py), ImVec2(x, y), IM_COL32(240, 240, 240, 255), 2.0f);
        }
        dl->AddCircleFilled(ImVec2(x, y), 4.0f, IM_COL32(250, 250, 250, 255));
    }

    if (showDates) {
        int stride = std::max(1, (int)((pts.size() + 5) / 6));
        for (size_t i = 0; i < pts.size(); i += (size_t)stride) {
            float x = std::min(std::max(p0.x, mapX(pts[i].x) - 30.0f), p1.x - 62.0f);
            dl->AddText(ImVec2(x, p1.y + 7), IM_COL32(165, 165, 165, 255), pts[i].date.c_str());
        }
        if ((pts.size() - 1) % (size_t)stride != 0) {
            float x = p1.x - 62.0f;
            dl->AddText(ImVec2(x, p1.y + 7), IM_COL32(165, 165, 165, 255), pts.back().date.c_str());
        }
    }

    for (size_t i = 0; i < pts.size(); ++i) {
        float x = mapX(pts[i].x), y = mapY(pts[i].y);
        ImGui::PushID((int)i);
        ImGui::SetCursorScreenPos(ImVec2(x - 6.0f, y - 6.0f));
        ImGui::InvisibleButton("##point", ImVec2(12.0f, 12.0f));
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("%s\n%s: %.3f %s", pts[i].date.c_str(), label, pts[i].y, unit);
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(ImVec2(cursor.x, cursor.y + h));
    ImGui::Spacing();
}

static void DrawMovementReadingForm(AppState& app) {
    if (!app.showMovementReadingForm) return;
    ImGui::SetNextWindowSize(ImVec2(480, 340), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Movement Health Reading");
    const char* title = app.editingReading ? "Edit Reading###MHReading" : "Add Reading###MHReading";
    if (ImGui::Begin(title, &app.showMovementReadingForm)) {
        SetFocusedPanel(app, "MovementReadingForm");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
            if (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                app.showMovementReadingForm = false;
                ClearReadingForm(app);
            }
            if (ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)))
                SubmitReadingForm(app);
        }
        std::vector<int> eligible = MovementHealthWatchIndices(app);
        int formWidx = -1;
        for (int i = 0; i < (int)eligible.size(); ++i)
            if (app.watches[eligible[i]].id == app.movementFormWatchId) { formWidx = i; break; }
        if (formWidx < 0 && !eligible.empty()) {
            formWidx = 0;
            app.movementFormWatchId = app.watches[eligible[0]].id;
        }

        if (eligible.empty()) {
            ImGui::TextDisabled("No eligible watches in collection.");
        } else {
            if (ImGui::Button("<##formPrevWatch")) {
                formWidx = (formWidx - 1 + (int)eligible.size()) % (int)eligible.size();
                app.movementFormWatchId = app.watches[eligible[formWidx]].id;
            }
            ImGui::SameLine();
            if (ImGui::BeginCombo("Watch", WatchLabel(app.watches[eligible[formWidx]]).c_str())) {
                for (int i = 0; i < (int)eligible.size(); ++i) {
                    int wi = eligible[i];
                    bool isSel = (i == formWidx);
                    if (ImGui::Selectable(WatchLabel(app.watches[wi]).c_str(), isSel)) {
                        formWidx = i;
                        app.movementFormWatchId = app.watches[wi].id;
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            if (ImGui::Button(">##formNextWatch")) {
                formWidx = (formWidx + 1) % (int)eligible.size();
                app.movementFormWatchId = app.watches[eligible[formWidx]].id;
            }
        }
        ImGui::Separator();
        ImGui::InputText("Date", app.fReadingDate, sizeof(app.fReadingDate));
        ImGui::SameLine();
        ImGui::TextDisabled("(YYYY-MM-DD)");
        ImGui::InputText("Accuracy (s/day)", app.fReadingAccuracy, sizeof(app.fReadingAccuracy));
        ImGui::InputText("Beat Error (ms)", app.fReadingBeatError, sizeof(app.fReadingBeatError));
        ImGui::InputText("Amplitude (degrees)", app.fReadingAmplitude, sizeof(app.fReadingAmplitude));
        ImGui::TextDisabled("Accuracy is negative for slow, positive for fast.");
        ImGui::Separator();
        if (ImGui::Button(app.editingReading ? "Save Reading" : "Add Reading")) {
            SubmitReadingForm(app);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel##reading")) {
            app.showMovementReadingForm = false;
            ClearReadingForm(app);
        }
    }
    ImGui::End();
}

static void DrawMovementHealthWindow(AppState& app) {
    if (!app.showMovementHealth) return;
    EnsureMovementWatch(app);
    ImGui::SetNextWindowSize(ImVec2(1020, 680), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Movement Health");
    if (ImGui::Begin("Movement Health", &app.showMovementHealth)) {
        SetFocusedPanel(app, "MovementHealth");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() &&
            ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showMovementHealth = false;
        }
        if (MovementHealthWatchIndices(app).empty()) {
            ImGui::TextDisabled("Movement health tracks mechanical, automatic, and solar watches.");
            ImGui::TextDisabled("No eligible watches in the collection yet.");
        } else {
            int widx = MovementWatchIndex(app);
            if (widx < 0) { EnsureMovementWatch(app); widx = MovementWatchIndex(app); }
            if (ImGui::Button("<##mhPrevWatch")) ShiftMovementWatch(app, -1);
            ImGui::SameLine();
            ImGui::Text("Watch: %s", WatchLabel(app.watches[widx]).c_str());
            ImGui::SameLine();
            if (ImGui::Button(">##mhNextWatch")) ShiftMovementWatch(app, 1);
            ImGui::SameLine();
            if (ImGui::Button("Add Reading")) OpenAddReadingForm(app, app.movementWatchId);

            ImGui::Separator();

            std::vector<int> order = SortedReadingIndices(app, app.movementWatchId);
            std::vector<GraphPoint> accuracyPts, beatPts, ampPts;
            for (int i : order) {
                const MovementReading& r = app.readings[i];
                double x = DateToDayNumber(r.date);
                accuracyPts.push_back({x, r.accuracy, r.date});
                beatPts.push_back({x, r.beatError, r.date});
                ampPts.push_back({x, r.amplitude, r.date});
            }
            double xlo = accuracyPts.empty() ? 0.0 : accuracyPts.front().x;
            double xhi = accuracyPts.empty() ? 1.0 : accuracyPts.back().x;
            if (xhi - xlo < 1e-9) {
                for (size_t i = 0; i < accuracyPts.size(); ++i) {
                    accuracyPts[i].x = (double)i;
                    beatPts[i].x = (double)i;
                    ampPts[i].x = (double)i;
                }
                xlo = 0.0;
                xhi = std::max(1.0, (double)accuracyPts.size() - 1);
            }

            FocusPaletteSectionChild(app, "MovementHealth/Graph");
            ImGui::BeginChild("##mhtrends", ImVec2(-320, 0), true);
            DrawLineGraph("Accuracy (s/day, +fast / -slow)", "s/day", accuracyPts, xlo, xhi, true, false);
            DrawLineGraph("Beat Error (ms)", "ms", beatPts, xlo, xhi, true, false);
            DrawLineGraph("Amplitude (degrees)", "deg", ampPts, xlo, xhi, false, true);
            ImGui::EndChild();

            ImGui::SameLine();

            FocusPaletteSectionChild(app, "MovementHealth/Readings");
            ImGui::BeginChild("##mhreadings", ImVec2(0, 0), true);
            ImGui::Text("Readings (%zu)", order.size());
            ImGui::Separator();
            bool listFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput;
            if (listFocused) {
                if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) ShiftMovementReading(app, 1);
                if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) ShiftMovementReading(app, -1);
                if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_E)) OpenEditReadingForm(app, app.movementSelectedReadingId);
                if (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_X)) DeleteReading(app, app.movementSelectedReadingId);
            }
            if (order.empty()) {
                ImGui::TextDisabled("No readings for this watch yet.");
                ImGui::TextDisabled("Use 'Add Reading' or the command palette.");
            }
            for (int i : order) {
                const MovementReading& r = app.readings[i];
                bool selected = (app.movementSelectedReadingId == r.id);
                char buf[160];
                snprintf(buf, sizeof(buf), "%s  A:%+.2f  BE:%.2f  Amp:%.0f##mhr%s",
                         r.date.c_str(), r.accuracy, r.beatError, r.amplitude, r.id.c_str());
                if (ImGui::Selectable(buf, selected)) app.movementSelectedReadingId = r.id;
                if (selected && (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_K) ||
                                 ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)))
                    ImGui::SetScrollHereY(0.5f);
            }
            ImGui::Separator();
            if (ImGui::Button("Edit##mh")) OpenEditReadingForm(app, app.movementSelectedReadingId);
            ImGui::SameLine();
            if (ImGui::Button("Delete##mh")) DeleteReading(app, app.movementSelectedReadingId);
            ImGui::EndChild();
        }
    }
    ImGui::End();
    DrawMovementReadingForm(app);
}

static void DrawTimeSetterWindow(AppState& app) {
    if (!app.showTimeSetter) return;

    ImGui::SetNextWindowSize(ImVec2(440, 590), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Time Setter Clock");
    if (ImGui::Begin("Time Setter Clock", &app.showTimeSetter)) {
        SetFocusedPanel(app, "TimeSetter");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() &&
            ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showTimeSetter = false;
        }

        if (!app.timeSetterFrozen) app.timeSetterFrozenAt = (int64_t)std::time(nullptr);
        std::time_t shownAt = (std::time_t)app.timeSetterFrozenAt;
        std::tm localTime = {};
        if (const std::tm* local = std::localtime(&shownAt)) localTime = *local;

        const ImVec4 accent = kThemes[std::clamp(app.activeTheme, 0, ThemeCount() - 1)].accent;
        const ImU32 accentCol = ImGui::ColorConvertFloat4ToU32(accent);
        const ImU32 faceCol = IM_COL32(13, 19, 25, 255);
        const ImU32 mutedCol = IM_COL32(133, 151, 163, 255);
        const ImU32 handCol = IM_COL32(235, 239, 234, 255);

        const float canvasW = std::max(300.0f, ImGui::GetContentRegionAvail().x);
        const float canvasH = 346.0f;
        ImVec2 canvasPos = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 clockCenter(canvasPos.x + canvasW * 0.5f, canvasPos.y + 137.0f);
        const float radius = std::min(116.0f, canvasW * 0.39f);

        // Layered bezel and dial give the reference clock a watch-face feel.
        dl->AddCircleFilled(clockCenter, radius + 9.0f, IM_COL32(6, 9, 12, 255), 96);
        dl->AddCircle(clockCenter, radius + 8.0f, IM_COL32(95, 111, 121, 255), 96, 1.5f);
        dl->AddCircle(clockCenter, radius + 3.0f, accentCol, 96, 1.0f);
        dl->AddCircleFilled(clockCenter, radius, faceCol, 96);
        dl->AddCircle(clockCenter, radius - 7.0f, IM_COL32(44, 58, 66, 255), 96, 1.0f);

        const float pi = 3.14159265358979323846f;
        for (int i = 0; i < 60; ++i) {
            const float angle = (float)i * (2.0f * pi / 60.0f) - pi * 0.5f;
            const bool major = (i % 5 == 0);
            const float outer = radius - 12.0f;
            const float inner = radius - (major ? 27.0f : 19.0f);
            ImVec2 a(clockCenter.x + std::cos(angle) * inner, clockCenter.y + std::sin(angle) * inner);
            ImVec2 b(clockCenter.x + std::cos(angle) * outer, clockCenter.y + std::sin(angle) * outer);
            dl->AddLine(a, b, major ? IM_COL32(220, 226, 222, 255) : IM_COL32(98, 116, 124, 220), major ? 2.0f : 1.0f);
        }

        for (int hour = 1; hour <= 12; ++hour) {
            const float angle = (float)hour * (2.0f * pi / 12.0f) - pi * 0.5f;
            const float textRadius = radius - 43.0f;
            char number[4];
            snprintf(number, sizeof(number), "%d", hour);
            ImVec2 textSize = ImGui::CalcTextSize(number);
            ImVec2 pos(clockCenter.x + std::cos(angle) * textRadius - textSize.x * 0.5f,
                       clockCenter.y + std::sin(angle) * textRadius - textSize.y * 0.5f);
            dl->AddText(pos, IM_COL32(225, 230, 226, 255), number);
        }

        const float seconds = (float)localTime.tm_sec;
        const float minuteValue = (float)localTime.tm_min + seconds / 60.0f;
        const float hourValue = (float)(localTime.tm_hour % 12) + minuteValue / 60.0f;
        auto handPoint = [&](float value, float units, float length) {
            const float angle = value * (2.0f * pi / units) - pi * 0.5f;
            return ImVec2(clockCenter.x + std::cos(angle) * length, clockCenter.y + std::sin(angle) * length);
        };
        // Small shadows lift the hands off the dial.
        dl->AddLine(clockCenter, handPoint(hourValue, 12.0f, radius * 0.49f), IM_COL32(0, 0, 0, 150), 7.0f);
        dl->AddLine(clockCenter, handPoint(minuteValue, 60.0f, radius * 0.72f), IM_COL32(0, 0, 0, 150), 5.0f);
        dl->AddLine(clockCenter, handPoint(seconds, 60.0f, radius * 0.82f), IM_COL32(0, 0, 0, 150), 2.0f);
        dl->AddLine(clockCenter, handPoint(hourValue, 12.0f, radius * 0.49f), handCol, 5.0f);
        dl->AddLine(clockCenter, handPoint(minuteValue, 60.0f, radius * 0.72f), handCol, 3.0f);
        dl->AddLine(clockCenter, handPoint(seconds, 60.0f, radius * 0.82f), accentCol, 1.5f);
        dl->AddCircleFilled(clockCenter, 5.0f, accentCol, 24);
        dl->AddCircleFilled(clockCenter, 2.0f, handCol, 24);

        char digital[32] = {};
        char date[80] = {};
        char zone[32] = {};
        std::strftime(digital, sizeof(digital), "%H:%M:%S", &localTime);
        std::strftime(date, sizeof(date), "%A, %B %d", &localTime);
        std::strftime(zone, sizeof(zone), "%Z", &localTime);
        const char* zoneLabel = zone[0] ? zone : "LOCAL TIME";
        ImVec2 digitalSize = ImGui::GetFont()->CalcTextSizeA(30.0f, 1000.0f, 0.0f, digital);
        dl->AddText(ImGui::GetFont(), 30.0f,
                    ImVec2(canvasPos.x + (canvasW - digitalSize.x) * 0.5f, canvasPos.y + 268.0f),
                    IM_COL32(243, 246, 240, 255), digital);
        ImVec2 dateSize = ImGui::CalcTextSize(date);
        dl->AddText(ImVec2(canvasPos.x + (canvasW - dateSize.x) * 0.5f, canvasPos.y + 306.0f), mutedCol, date);
        ImVec2 zoneSize = ImGui::CalcTextSize(zoneLabel);
        dl->AddText(ImVec2(canvasPos.x + (canvasW - zoneSize.x) * 0.5f, canvasPos.y + 326.0f), accentCol, zoneLabel);
        ImGui::Dummy(ImVec2(canvasW, canvasH));

        ImGui::Spacing();
        const char* holdLabel = app.timeSetterFrozen ? "Resume live clock" : "Hold this second";
        float holdWidth = ImGui::CalcTextSize(holdLabel).x + ImGui::GetStyle().FramePadding.x * 2.0f;
        float syncWidth = ImGui::CalcTextSize("Sync to now").x + ImGui::GetStyle().FramePadding.x * 2.0f;
        float buttonsWidth = holdWidth + syncWidth + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX(std::max(ImGui::GetStyle().WindowPadding.x,
            (ImGui::GetWindowWidth() - buttonsWidth) * 0.5f));
        ImGui::PushStyleColor(ImGuiCol_Button, accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(accent.x * 1.12f, accent.y * 1.12f, accent.z * 1.12f, accent.w));
        if (ImGui::Button(holdLabel)) {
            if (app.timeSetterFrozen) {
                app.timeSetterFrozen = false;
            } else {
                app.timeSetterFrozenAt = (int64_t)std::time(nullptr);
                app.timeSetterFrozen = true;
            }
        }
        ImGui::PopStyleColor(2);
        ImGui::SameLine();
        if (ImGui::Button("Sync to now")) {
            app.timeSetterFrozen = false;
            app.timeSetterFrozenAt = (int64_t)std::time(nullptr);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextWrapped("Use this local-time reference to set your watch by hand. Hold the clock to keep a steady second while you work; sync to now to catch up.");
        if (app.timeSetterFrozen)
            ImGui::TextColored(accent, "Reference held at %s", digital);
        else
            ImGui::TextDisabled("Live system time  ·  Not connected to the watch");
    }
    ImGui::End();
}

enum class CommandScope {
    Global,
    Collection,
    AddWatch,
    Journal,
    WatchDatabase,
    CollectionTrends,
    CollectionValue,
    MarketTrends,
    MovementHealth,
    CalibreDatabase,
    CalibreForm,
    Themes,
    Keybindings,
    FileDialog
};

struct CommandItem {
    std::string name;
    std::string hint;
    void (*action)(AppState&);
    CommandScope scope = CommandScope::Global;
    std::string payload = {};
    std::string id;
};

static void EnsureJournalDate(AppState& app) {
    if (app.journalYear == 0) {
        std::time_t t = std::time(nullptr);
        std::tm* now = std::localtime(&t);
        app.journalYear = now->tm_year + 1900;
        app.journalMonth = now->tm_mon + 1;
        app.journalSelectedDay = now->tm_mday;
    }
}

static void LoadJournalNotesToBuffer(AppState& app, const std::string& date) {
    memset(app.journalNotes, 0, sizeof(app.journalNotes));
    JournalEntry* e = FindJournalEntry(app, date);
    if (e) snprintf(app.journalNotes, sizeof(app.journalNotes), "%s", e->notes.c_str());
}

static void SubmitWatchForm(AppState& app);

static void ShiftJournalMonth(AppState& app, int delta) {
    EnsureJournalDate(app);
    app.journalMonth += delta;
    while (app.journalMonth < 1) { app.journalMonth += 12; app.journalYear--; }
    while (app.journalMonth > 12) { app.journalMonth -= 12; app.journalYear++; }
    int dim = DaysInMonth(app.journalYear, app.journalMonth);
    if (app.journalSelectedDay > dim) app.journalSelectedDay = dim;
    LoadJournalNotesToBuffer(app, DateKey(app.journalYear, app.journalMonth, app.journalSelectedDay));
}

static void ShiftJournalDay(AppState& app, int delta) {
    EnsureJournalDate(app);
    std::tm t = {};
    t.tm_year = app.journalYear - 1900;
    t.tm_mon = app.journalMonth - 1;
    t.tm_mday = app.journalSelectedDay + delta;
    t.tm_hour = 12;
    std::mktime(&t);
    app.journalYear = t.tm_year + 1900;
    app.journalMonth = t.tm_mon + 1;
    app.journalSelectedDay = t.tm_mday;
    LoadJournalNotesToBuffer(app, DateKey(app.journalYear, app.journalMonth, app.journalSelectedDay));
}

static void GoJournalToday(AppState& app) {
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    app.journalYear = now->tm_year + 1900;
    app.journalMonth = now->tm_mon + 1;
    app.journalSelectedDay = now->tm_mday;
    LoadJournalNotesToBuffer(app, DateKey(app.journalYear, app.journalMonth, app.journalSelectedDay));
}

static void CmdEditWatch(AppState& app) { OpenEditWatch(app, app.selectedIndex); }
static void CmdDeleteWatch(AppState& app) {
    if (app.selectedIndex >= 0 && app.selectedIndex < (int)app.watches.size()) {
        app.requestDeleteConfirm = true;
        RequestFocus(app, "Collection");
    } else SetStatus(app, "No watch selected.");
}
static void CmdSubmitWatchForm(AppState& app) { SubmitWatchForm(app); }
static void CmdBrowseImage(AppState& app) {
    if (!app.showAddWatch) OpenAddWatch(app);
    OpenFileDialog(app, 0);
}
static void OpenCalibrePicker(AppState& app) {
    app.showCalibrePicker = true;
    app.calibrePickerFilter[0] = '\0';
    app.calibrePickerSelection = 0;
    app.calibrePickerFocusFilter = true;
}
static void CmdWatchFormPickCalibre(AppState& app) {
    if (!app.showAddWatch) OpenAddWatch(app);
    OpenCalibrePicker(app);
}
static void CmdAddCalibre(AppState& app) { OpenAddCalibreForm(app); }
static void CmdCalibreDatabaseEdit(AppState& app) {
    OpenEditCalibreForm(app, FindCalibreIndex(app, app.selectedCalibreId));
}
static void CmdCalibreDatabaseDelete(AppState& app) {
    if (FindCalibreIndex(app, app.selectedCalibreId) >= 0) {
        app.calibreRequestDeleteConfirm = true;
        app.showCalibreDatabase = true;
    } else SetStatus(app, "No calibre selected to delete.");
}
static void CmdCalibreDatabaseNewWatch(AppState& app) {
    int idx = FindCalibreIndex(app, app.selectedCalibreId);
    if (idx < 0) { SetStatus(app, "No calibre selected."); return; }
    OpenAddWatch(app);
    ApplyCalibreToWatchForm(app, idx);
}
static void CmdCalibreDatabasePrev(AppState& app) {
    app.showCalibreDatabase = true;
    ShiftCalibreSelection(app, -1);
    RequestFocus(app, "Calibre Database");
}
static void CmdCalibreDatabaseNext(AppState& app) {
    app.showCalibreDatabase = true;
    ShiftCalibreSelection(app, 1);
    RequestFocus(app, "Calibre Database");
}
static void CloseCalibreFormAndFocus(AppState& app) {
    bool wasFromPicker = app.calibreFormFromPicker;
    app.showCalibreForm = false;
    app.calibreFormFromPicker = false;
    ClearCalibreForm(app);
    if (wasFromPicker && app.showAddWatch) RequestFocus(app, "AddWatch");
    else if (app.showCalibreDatabase) RequestFocus(app, "Calibre Database");
}
static void CmdCalibreFormSubmit(AppState& app) {
    if (app.showCalibreForm) SubmitCalibreForm(app);
    else SetStatus(app, "No calibre form is open.");
}
static void CmdCalibreFormCancel(AppState& app) {
    if (app.showCalibreForm) {
        CloseCalibreFormAndFocus(app);
        SetStatus(app, "Calibre form cancelled.");
    } else SetStatus(app, "No calibre form is open.");
}
static void CmdCalibreFormBrowseImage(AppState& app) {
    if (!app.showCalibreForm) OpenAddCalibreForm(app);
    OpenFileDialog(app, 1);
}
static void CmdShowJournal(AppState& app) {
    EnsureJournalDate(app);
    app.showJournal = true;
    LoadJournalNotesToBuffer(app, DateKey(app.journalYear, app.journalMonth, app.journalSelectedDay));
    RequestFocus(app, "Journal");
}
static void CmdJournalPrevMonth(AppState& app) { ShiftJournalMonth(app, -1); }
static void CmdJournalNextMonth(AppState& app) { ShiftJournalMonth(app, 1); }
static void CmdJournalToday(AppState& app) { GoJournalToday(app); }
static void CmdSave(AppState& app) { SaveCollection(app); SetStatus(app, "Collection saved."); }
static void CmdShowThemes(AppState& app) {
    app.themeBeforeDialog = app.activeTheme;
    app.themeSelection = app.activeTheme;
    ApplyTheme(kThemes[app.themeSelection]);
    app.showThemes = true;
    app.themesIgnoreEnterFrames = 2;
    RequestFocus(app, "Themes");
}
static void CmdMovementHealthAddReading(AppState& app) {
    OpenAddReadingForm(app, app.movementWatchId);
}
static void CmdMovementHealthSubmitReading(AppState& app) {
    if (app.showMovementReadingForm) SubmitReadingForm(app);
    else SetStatus(app, "No reading form is open.");
}
static void CmdMovementHealthCancelReading(AppState& app) {
    if (app.showMovementReadingForm) {
        app.showMovementReadingForm = false;
        ClearReadingForm(app);
        SetStatus(app, "Reading form cancelled.");
    } else SetStatus(app, "No reading form is open.");
}
static void CmdMovementHealthEditReading(AppState& app) {
    OpenEditReadingForm(app, app.movementSelectedReadingId);
}
static void CmdMovementHealthDeleteReading(AppState& app) {
    DeleteReading(app, app.movementSelectedReadingId);
}
static void CmdMovementHealthPrevWatch(AppState& app) {
    app.showMovementHealth = true;
    ShiftMovementWatch(app, -1);
    RequestFocus(app, "Movement Health");
}
static void CmdMovementHealthNextWatch(AppState& app) {
    app.showMovementHealth = true;
    ShiftMovementWatch(app, 1);
    RequestFocus(app, "Movement Health");
}
static void CmdMovementHealthPrevReading(AppState& app) {
    app.showMovementHealth = true;
    ShiftMovementReading(app, -1);
    RequestFocus(app, "Movement Health");
}
static void CmdMovementHealthNextReading(AppState& app) {
    app.showMovementHealth = true;
    ShiftMovementReading(app, 1);
    RequestFocus(app, "Movement Health");
}
static void CmdMovementHealthFormPrevWatch(AppState& app) {
    std::vector<int> eligible = MovementHealthWatchIndices(app);
    if (eligible.empty()) return;
    int pos = -1;
    for (int i = 0; i < (int)eligible.size(); ++i)
        if (app.watches[eligible[i]].id == app.movementFormWatchId) { pos = i; break; }
    pos = (pos - 1 + (int)eligible.size()) % (int)eligible.size();
    app.movementFormWatchId = app.watches[eligible[pos]].id;
    RequestFocus(app, "Movement Health Reading");
}
static void CmdMovementHealthFormNextWatch(AppState& app) {
    std::vector<int> eligible = MovementHealthWatchIndices(app);
    if (eligible.empty()) return;
    int pos = -1;
    for (int i = 0; i < (int)eligible.size(); ++i)
        if (app.watches[eligible[i]].id == app.movementFormWatchId) { pos = i; break; }
    pos = (pos + 1) % (int)eligible.size();
    app.movementFormWatchId = app.watches[eligible[pos]].id;
    RequestFocus(app, "Movement Health Reading");
}

static void CmdMarketTrendsAddPrice(AppState& app) {
    OpenAddPriceForm(app, app.marketWatchId);
}
static void CmdMarketTrendsSubmitPrice(AppState& app) {
    if (app.showMarketPriceForm) SubmitPriceForm(app);
    else SetStatus(app, "No price form is open.");
}
static void CmdMarketTrendsCancelPrice(AppState& app) {
    if (app.showMarketPriceForm) {
        app.showMarketPriceForm = false;
        ClearPriceForm(app);
        SetStatus(app, "Price form cancelled.");
    } else SetStatus(app, "No price form is open.");
}
static void CmdMarketTrendsEditPrice(AppState& app) {
    OpenEditPriceForm(app, app.marketSelectedPriceId);
}
static void CmdMarketTrendsDeletePrice(AppState& app) {
    DeletePriceEntry(app, app.marketSelectedPriceId);
}
static void CmdMarketTrendsPrevWatch(AppState& app) {
    app.showMarketTrends = true;
    ShiftMarketWatch(app, -1);
    RequestFocus(app, "Market Trends");
}
static void CmdMarketTrendsNextWatch(AppState& app) {
    app.showMarketTrends = true;
    ShiftMarketWatch(app, 1);
    RequestFocus(app, "Market Trends");
}
static void CmdMarketTrendsPrevPrice(AppState& app) {
    app.showMarketTrends = true;
    ShiftMarketPriceSelection(app, -1);
    RequestFocus(app, "Market Trends");
}
static void CmdMarketTrendsNextPrice(AppState& app) {
    app.showMarketTrends = true;
    ShiftMarketPriceSelection(app, 1);
    RequestFocus(app, "Market Trends");
}
static void CmdMarketTrendsFormPrevWatch(AppState& app) {
    if (app.watches.empty()) return;
    int idx = -1;
    for (int i = 0; i < (int)app.watches.size(); ++i)
        if (app.watches[i].id == app.marketFormWatchId) { idx = i; break; }
    if (idx < 0) idx = 0;
    idx = (idx - 1 + (int)app.watches.size()) % (int)app.watches.size();
    app.marketFormWatchId = app.watches[idx].id;
    RequestFocus(app, "Market Price Entry");
}
static void CmdMarketTrendsFormNextWatch(AppState& app) {
    if (app.watches.empty()) return;
    int idx = -1;
    for (int i = 0; i < (int)app.watches.size(); ++i)
        if (app.watches[i].id == app.marketFormWatchId) { idx = i; break; }
    if (idx < 0) idx = 0;
    idx = (idx + 1) % (int)app.watches.size();
    app.marketFormWatchId = app.watches[idx].id;
    RequestFocus(app, "Market Price Entry");
}

static void CmdFocusPaletteSection(AppState& app) {
    const std::string& section = app.palettePayload;
    app.commandFocusSection = section;
    if (section.rfind("Collection/", 0) == 0) RequestFocus(app, "Collection");
    else if (section.rfind("Journal/", 0) == 0) RequestFocus(app, "Journal");
    else if (section.rfind("WatchDatabase/", 0) == 0) RequestFocus(app, "Watch Database");
    else if (section.rfind("CalibreDatabase/", 0) == 0) RequestFocus(app, "Calibre Database");
    else if (section.rfind("MarketTrends/", 0) == 0) RequestFocus(app, "Market Trends");
    else if (section.rfind("MovementHealth/", 0) == 0) RequestFocus(app, "Movement Health");
    else if (section.rfind("CollectionTrends/", 0) == 0) RequestFocus(app, "Collection Trends");
    else if (section.rfind("CollectionValue/", 0) == 0) RequestFocus(app, "Watch Collection Value");
    else if (section.rfind("Themes/", 0) == 0) RequestFocus(app, "Themes");

    if (section == "Collection/Watch filter") { app.collectionFocusFilter = true; app.commandFocusSection.clear(); }
    else if (section == "WatchDatabase/Filter") { app.databaseFocusFilter = true; app.commandFocusSection.clear(); }
    else if (section == "CalibreDatabase/Filter") { app.calibreFocusFilter = true; app.commandFocusSection.clear(); }
    else if (section == "Journal/Worn watches filter") { app.journalFocusWornFilter = true; app.commandFocusSection.clear(); }
    else if (section == "Journal/Worn watches") { app.journalFocusWorn = true; }
    else if (section == "Journal/Notes") { app.journalFocusNotes = true; app.commandFocusSection.clear(); }
    else if (section == "Journal/Calendar") {
        app.journalFocusWorn = false;
        app.journalFocusNotes = false;
        app.journalFocusWornFilter = false;
    }
}

static void FocusPaletteSectionChild(AppState& app, const char* section) {
    if (app.commandFocusSection == section) {
        ImGui::SetNextWindowFocus();
        app.commandFocusSection.clear();
    }
}

static const CommandItem kCommands[] = {
    { "Edit Watch",             "Edit the selected watch",           CmdEditWatch,                 CommandScope::Collection, {}, "watch.edit" },
    { "Delete Watch",           "Delete the selected watch",         CmdDeleteWatch,              CommandScope::Collection, {}, "watch.delete" },
    { "Save Watch Form",        "Submit Add/Edit Watch form",        CmdSubmitWatchForm,          CommandScope::AddWatch, {}, "watch_form.save" },
    { "Browse for Image",       "Open image file picker",            CmdBrowseImage,              CommandScope::AddWatch, {}, "watch_form.browse_image" },
    { "Watch Form: Pick Calibre from DB", "Choose calibre from Calibre Database", CmdWatchFormPickCalibre, CommandScope::AddWatch, {}, "watch_form.pick_calibre" },
    { "Journal: Previous Month", "Go back one month",                 CmdJournalPrevMonth,         CommandScope::Journal, {}, "journal.previous_month" },
    { "Journal: Next Month",     "Go forward one month",              CmdJournalNextMonth,         CommandScope::Journal, {}, "journal.next_month" },
    { "Journal: Today",          "Jump to today",                     CmdJournalToday,             CommandScope::Journal, {}, "journal.today" },
    { "Calibre Database: Edit Calibre", "Edit the selected calibre", CmdCalibreDatabaseEdit,       CommandScope::CalibreDatabase, {}, "calibre_database.edit" },
    { "Calibre Database: Delete Calibre", "Delete the selected calibre", CmdCalibreDatabaseDelete, CommandScope::CalibreDatabase, {}, "calibre_database.delete" },
    { "Calibre Database: Previous Calibre", "Select previous calibre", CmdCalibreDatabasePrev,    CommandScope::CalibreDatabase, {}, "calibre_database.previous" },
    { "Calibre Database: Next Calibre", "Select next calibre",       CmdCalibreDatabaseNext,      CommandScope::CalibreDatabase, {}, "calibre_database.next" },
    { "Calibre Database: New Watch with Calibre", "Create a watch using this calibre", CmdCalibreDatabaseNewWatch, CommandScope::CalibreDatabase, {}, "calibre_database.new_watch" },
    { "Calibre Form: Save",      "Save the calibre form",             CmdCalibreFormSubmit,        CommandScope::CalibreForm, {}, "calibre_form.save" },
    { "Calibre Form: Cancel",    "Close the calibre form",           CmdCalibreFormCancel,        CommandScope::CalibreForm, {}, "calibre_form.cancel" },
    { "Calibre Form: Browse Image", "Browse for a calibre image",     CmdCalibreFormBrowseImage,   CommandScope::CalibreForm, {}, "calibre_form.browse_image" },
    { "Market Trends: Add Price", "Open price entry form",            CmdMarketTrendsAddPrice,     CommandScope::MarketTrends, {}, "market_trends.add_price" },
    { "Market Trends: Submit Price", "Save the price form",           CmdMarketTrendsSubmitPrice,  CommandScope::MarketTrends, {}, "market_trends.submit_price" },
    { "Market Trends: Cancel Price", "Close the price form",          CmdMarketTrendsCancelPrice,  CommandScope::MarketTrends, {}, "market_trends.cancel_price" },
    { "Market Trends: Edit Price", "Edit the selected price entry",   CmdMarketTrendsEditPrice,    CommandScope::MarketTrends, {}, "market_trends.edit_price" },
    { "Market Trends: Delete Price", "Delete the selected price entry", CmdMarketTrendsDeletePrice, CommandScope::MarketTrends, {}, "market_trends.delete_price" },
    { "Market Trends: Previous Watch", "View previous watch's prices", CmdMarketTrendsPrevWatch,  CommandScope::MarketTrends, {}, "market_trends.previous_watch" },
    { "Market Trends: Next Watch", "View next watch's prices",        CmdMarketTrendsNextWatch,    CommandScope::MarketTrends, {}, "market_trends.next_watch" },
    { "Market Trends: Previous Price", "Select previous price entry", CmdMarketTrendsPrevPrice,   CommandScope::MarketTrends, {}, "market_trends.previous_price" },
    { "Market Trends: Next Price", "Select next price entry",         CmdMarketTrendsNextPrice,   CommandScope::MarketTrends, {}, "market_trends.next_price" },
    { "Market Trends: Form Prev Watch", "Choose previous watch in form", CmdMarketTrendsFormPrevWatch, CommandScope::MarketTrends, {}, "market_trends.form_previous_watch" },
    { "Market Trends: Form Next Watch", "Choose next watch in form",  CmdMarketTrendsFormNextWatch, CommandScope::MarketTrends, {}, "market_trends.form_next_watch" },
    { "Movement Health: Add Reading", "Open reading entry form",     CmdMovementHealthAddReading, CommandScope::MovementHealth, {}, "movement_health.add_reading" },
    { "Movement Health: Submit Reading", "Save the reading form",    CmdMovementHealthSubmitReading, CommandScope::MovementHealth, {}, "movement_health.submit_reading" },
    { "Movement Health: Cancel Reading", "Close the reading form",   CmdMovementHealthCancelReading, CommandScope::MovementHealth, {}, "movement_health.cancel_reading" },
    { "Movement Health: Edit Reading", "Edit the selected reading",  CmdMovementHealthEditReading, CommandScope::MovementHealth, {}, "movement_health.edit_reading" },
    { "Movement Health: Delete Reading", "Delete the selected reading", CmdMovementHealthDeleteReading, CommandScope::MovementHealth, {}, "movement_health.delete_reading" },
    { "Movement Health: Previous Watch", "View previous watch's readings", CmdMovementHealthPrevWatch, CommandScope::MovementHealth, {}, "movement_health.previous_watch" },
    { "Movement Health: Next Watch", "View next watch's readings",   CmdMovementHealthNextWatch,   CommandScope::MovementHealth, {}, "movement_health.next_watch" },
    { "Movement Health: Previous Reading", "Select previous reading", CmdMovementHealthPrevReading, CommandScope::MovementHealth, {}, "movement_health.previous_reading" },
    { "Movement Health: Next Reading", "Select next reading",        CmdMovementHealthNextReading, CommandScope::MovementHealth, {}, "movement_health.next_reading" },
    { "Movement Health: Form Prev Watch", "Choose previous watch in form", CmdMovementHealthFormPrevWatch, CommandScope::MovementHealth, {}, "movement_health.form_previous_watch" },
    { "Movement Health: Form Next Watch", "Choose next watch in form", CmdMovementHealthFormNextWatch, CommandScope::MovementHealth, {}, "movement_health.form_next_watch" },
    { "Save Collection",         "Save data to disk",                 CmdSave,                      CommandScope::Global, {}, "collection.save" },
};
static const int kCommandCount = (int)(sizeof(kCommands) / sizeof(kCommands[0]));

static void CmdJumpCollection(AppState& app);
static void CmdJumpAddWatch(AppState& app);
static void CmdJumpJournal(AppState& app);
static void CmdJumpWatchDatabase(AppState& app);
static void CmdJumpCalibreDatabase(AppState& app);
static void CmdJumpCalibreForm(AppState& app);
static void CmdJumpCollectionTrends(AppState& app);
static void CmdJumpCollectionValue(AppState& app);
static void CmdJumpMarketTrends(AppState& app);
static void CmdJumpMovementHealth(AppState& app);
static void CmdJumpThemes(AppState& app);
static void CmdJumpKeybindings(AppState& app);
static void CmdJumpTimeSetter(AppState& app);

struct WindowCommandDef {
    const char* id;
    const char* name;
    const char* hint;
    void (*action)(AppState&);
};

static const WindowCommandDef kWindowCommands[] = {
    { "window.collection", "Collection", "Open or focus the watch collection", CmdJumpCollection },
    { "window.watch_form", "Add Watch", "Open the watch form", CmdJumpAddWatch },
    { "window.journal", "Journal", "Open or focus the wear journal", CmdJumpJournal },
    { "window.watch_database", "Watch Database", "Open or focus the editable watch table", CmdJumpWatchDatabase },
    { "window.calibre_database", "Calibre Database", "Open or focus the movement database", CmdJumpCalibreDatabase },
    { "window.calibre_form", "Calibre Form", "Open or focus the add/edit calibre form", CmdJumpCalibreForm },
    { "window.collection_trends", "Collection Trends", "Open or focus collection trends", CmdJumpCollectionTrends },
    { "window.collection_value", "Collection Value", "Open or focus collection value", CmdJumpCollectionValue },
    { "window.market_trends", "Market Trends", "Open or focus market trends", CmdJumpMarketTrends },
    { "window.movement_health", "Movement Health", "Open or focus movement health", CmdJumpMovementHealth },
    { "window.time_setter", "Time Setter Clock", "Open a precision reference clock for setting watches", CmdJumpTimeSetter },
    { "window.themes", "Themes", "Open or focus theme settings", CmdJumpThemes },
    { "window.keybindings", "Keybindings", "Open or focus keyboard shortcuts", CmdJumpKeybindings },
};

struct SectionCommandDef {
    const char* id;
    const char* panel;
    const char* name;
    const char* hint;
    const char* target;
};

static const SectionCommandDef kSectionCommands[] = {
    { "collection.filter", "Collection", "Watch filter", "Focus the collection filter", "Collection/Watch filter" },
    { "collection.watches", "Collection", "Watch list", "Focus the watches list", "Collection/Watches" },
    { "collection.details", "Collection", "Watch details", "Focus the selected watch details", "Collection/Details" },
    { "journal.calendar", "Journal", "Calendar", "Focus the journal calendar", "Journal/Calendar" },
    { "journal.day_details", "Journal", "Day details", "Focus the selected day's details", "Journal/Day details" },
    { "journal.worn_filter", "Journal", "Worn watches filter", "Focus the worn watches filter", "Journal/Worn watches filter" },
    { "journal.worn_watches", "Journal", "Worn watches", "Focus the worn watches list", "Journal/Worn watches" },
    { "journal.notes", "Journal", "Notes", "Focus the journal notes", "Journal/Notes" },
    { "watch_database.filter", "WatchDatabase", "Watch filter", "Focus the database filter", "WatchDatabase/Filter" },
    { "watch_database.table", "WatchDatabase", "Watch table", "Focus the editable watch table", "WatchDatabase/Table" },
    { "calibre_database.filter", "CalibreDatabase", "Calibre filter", "Focus the calibre filter", "CalibreDatabase/Filter" },
    { "calibre_database.details", "CalibreDatabase", "Calibre details", "Focus the selected calibre details", "CalibreDatabase/Details" },
    { "market_trends.graph", "MarketTrends", "Price graph", "Focus the price graph", "MarketTrends/Graph" },
    { "market_trends.entries", "MarketTrends", "Price entries", "Focus the price entries list", "MarketTrends/Entries" },
    { "movement_health.graph", "MovementHealth", "Movement graph", "Focus the movement graph", "MovementHealth/Graph" },
    { "movement_health.readings", "MovementHealth", "Readings", "Focus the movement readings list", "MovementHealth/Readings" },
    { "collection_trends.charts", "CollectionTrends", "Trend charts", "Focus the collection trend charts", "CollectionTrends/Charts" },
    { "collection_value.table", "CollectionValue", "Value table", "Focus the watch value table", "CollectionValue/Table" },
    { "collection_value.brands", "CollectionValue", "Brand totals", "Focus the brand totals", "CollectionValue/Brands" },
    { "themes.list", "Themes", "Theme list", "Focus the theme list", "Themes/List" },
};

struct CommandPaletteConfig {
    std::vector<std::string> windows;
    std::unordered_map<std::string, std::vector<std::string>> sections;
    std::unordered_map<std::string, std::vector<std::string>> actions;
    std::vector<std::string> globalActions;
};

static CommandPaletteConfig gCommandPaletteConfig;

static std::string PaletteConfigPanelForScope(CommandScope scope) {
    switch (scope) {
        case CommandScope::Collection: return "Collection";
        case CommandScope::AddWatch: return "AddWatch";
        case CommandScope::Journal: return "Journal";
        case CommandScope::WatchDatabase: return "WatchDatabase";
        case CommandScope::CalibreDatabase: return "CalibreDatabase";
        case CommandScope::CalibreForm: return "CalibreForm";
        case CommandScope::CollectionTrends: return "CollectionTrends";
        case CommandScope::CollectionValue: return "CollectionValue";
        case CommandScope::MarketTrends: return "MarketTrends";
        case CommandScope::MovementHealth: return "MovementHealth";
        case CommandScope::Themes: return "Themes";
        case CommandScope::Keybindings: return "Keybindings";
        case CommandScope::FileDialog: return "FileDialog";
        case CommandScope::Global: break;
    }
    return {};
}

static CommandPaletteConfig DefaultCommandPaletteConfig() {
    CommandPaletteConfig config;
    for (const WindowCommandDef& command : kWindowCommands) config.windows.push_back(command.id);
    for (const SectionCommandDef& command : kSectionCommands)
        config.sections[command.panel].push_back(command.id);
    for (int i = 0; i < kCommandCount; ++i) {
        const CommandItem& command = kCommands[i];
        if (command.scope == CommandScope::Global) config.globalActions.push_back(command.id);
        else config.actions[PaletteConfigPanelForScope(command.scope)].push_back(command.id);
    }
    config.actions["MarketPriceForm"] = config.actions["MarketTrends"];
    config.actions["MovementReadingForm"] = config.actions["MovementHealth"];
    config.globalActions.push_back("palette.quit");
    return config;
}

static const char* kPaletteConfigPanels[] = {
    "Collection", "AddWatch", "Journal", "WatchDatabase", "CalibreDatabase", "CalibreForm",
    "CollectionTrends", "CollectionValue", "MarketTrends", "MarketPriceForm",
    "MovementHealth", "MovementReadingForm", "Themes", "Keybindings",
};

static void WritePaletteStringArray(std::ofstream& file, const char* key, const std::vector<std::string>& values) {
    file << key << " = [";
    if (values.empty()) {
        file << "]\n";
        return;
    }
    file << "\n";
    for (const std::string& value : values) file << "  \"" << value << "\",\n";
    file << "]\n";
}

static bool WriteDefaultCommandPaletteConfig(const fs::path& path) {
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) return false;
    std::ofstream file(path);
    if (!file) return false;

    CommandPaletteConfig config = DefaultCommandPaletteConfig();
    file << "# Command palette contents. Edit command IDs and restart WatchTome to apply.\n"
         << "# Labels, hints, and behavior are registered in the C++ command catalog.\n\n"
         << "[palette]\n";
    WritePaletteStringArray(file, "windows", config.windows);
    for (const char* panel : kPaletteConfigPanels) {
        file << "\n[window." << panel << "]\n";
        auto sections = config.sections.find(panel);
        WritePaletteStringArray(file, "sections", sections == config.sections.end() ? std::vector<std::string>{} : sections->second);
        auto actions = config.actions.find(panel);
        WritePaletteStringArray(file, "actions", actions == config.actions.end() ? std::vector<std::string>{} : actions->second);
    }
    file << "\n[global]\n";
    WritePaletteStringArray(file, "actions", config.globalActions);
    return file.good();
}

static std::string StripPaletteConfigComment(const std::string& line) {
    bool quoted = false;
    bool escaped = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (escaped) { escaped = false; continue; }
        if (quoted && ch == '\\') { escaped = true; continue; }
        if (ch == '"') quoted = !quoted;
        else if (ch == '#' && !quoted) return line.substr(0, i);
    }
    return line;
}

static int PaletteArrayBracketBalance(const std::string& text) {
    int balance = 0;
    bool quoted = false;
    bool escaped = false;
    for (char ch : text) {
        if (escaped) { escaped = false; continue; }
        if (quoted && ch == '\\') { escaped = true; continue; }
        if (ch == '"') quoted = !quoted;
        else if (!quoted && ch == '[') ++balance;
        else if (!quoted && ch == ']') --balance;
    }
    return balance;
}

static bool ParsePaletteStringArray(const std::string& text, std::vector<std::string>& values) {
    std::string input = Trim(text);
    if (input.size() < 2 || input.front() != '[' || input.back() != ']') return false;
    size_t i = 1;
    const size_t end = input.size() - 1;
    values.clear();
    while (i < end) {
        while (i < end && (std::isspace((unsigned char)input[i]) || input[i] == ',')) ++i;
        if (i == end) break;
        if (input[i++] != '"') return false;
        std::string value;
        bool closed = false;
        while (i < end) {
            char ch = input[i++];
            if (ch == '\\') {
                if (i >= end) return false;
                char escaped = input[i++];
                if (escaped != '\\' && escaped != '"') return false;
                value.push_back(escaped);
            } else if (ch == '"') {
                closed = true;
                break;
            } else {
                value.push_back(ch);
            }
        }
        if (!closed || value.empty()) return false;
        values.push_back(value);
        while (i < end && std::isspace((unsigned char)input[i])) ++i;
        if (i < end && input[i] != ',') return false;
    }
    return true;
}

static bool ParseCommandPaletteConfig(const fs::path& path, CommandPaletteConfig& config, std::string& error) {
    std::ifstream file(path);
    if (!file) { error = "could not open file"; return false; }

    CommandPaletteConfig parsed;
    std::string table;
    std::string line;
    int lineNumber = 0;
    bool sawWindows = false;
    bool sawGlobalActions = false;
    while (std::getline(file, line)) {
        ++lineNumber;
        line = Trim(StripPaletteConfigComment(line));
        if (line.empty()) continue;
        if (line.front() == '[') {
            if (line.back() != ']') { error = "line " + std::to_string(lineNumber) + ": malformed table"; return false; }
            table = Trim(line.substr(1, line.size() - 2));
            if (table != "palette" && table != "global" && table.rfind("window.", 0) != 0) {
                error = "line " + std::to_string(lineNumber) + ": unknown table " + table;
                return false;
            }
            continue;
        }

        size_t equals = line.find('=');
        if (equals == std::string::npos) { error = "line " + std::to_string(lineNumber) + ": expected key = value"; return false; }
        std::string key = Trim(line.substr(0, equals));
        std::string value = Trim(StripPaletteConfigComment(line.substr(equals + 1)));
        if (value.empty() || value.front() != '[') { error = "line " + std::to_string(lineNumber) + ": expected a string array"; return false; }
        while (PaletteArrayBracketBalance(value) > 0 && std::getline(file, line)) {
            ++lineNumber;
            value += "\n" + Trim(StripPaletteConfigComment(line));
        }
        if (PaletteArrayBracketBalance(value) != 0) { error = "line " + std::to_string(lineNumber) + ": unclosed array"; return false; }

        std::vector<std::string> values;
        if (!ParsePaletteStringArray(value, values)) { error = "line " + std::to_string(lineNumber) + ": invalid string array"; return false; }
        if (table == "palette" && key == "windows") {
            parsed.windows = std::move(values);
            sawWindows = true;
        } else if (table == "global" && key == "actions") {
            parsed.globalActions = std::move(values);
            sawGlobalActions = true;
        } else if (table.rfind("window.", 0) == 0 && key == "sections") {
            parsed.sections[table.substr(7)] = std::move(values);
        } else if (table.rfind("window.", 0) == 0 && key == "actions") {
            parsed.actions[table.substr(7)] = std::move(values);
        } else {
            error = "line " + std::to_string(lineNumber) + ": unsupported key " + key + " in [" + table + "]";
            return false;
        }
    }
    if (!sawWindows || !sawGlobalActions) {
        error = "[palette].windows and [global].actions are required";
        return false;
    }
    config = std::move(parsed);
    return true;
}

static bool PaletteIdIn(const std::vector<std::string>& ids, const std::string& id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

static bool ScopeAllowsPalettePanel(CommandScope scope, const std::string& panel) {
    if (PaletteConfigPanelForScope(scope) == panel) return true;
    if (scope == CommandScope::MarketTrends && panel == "MarketPriceForm") return true;
    if (scope == CommandScope::MovementHealth && panel == "MovementReadingForm") return true;
    return false;
}

static void ValidateCommandPaletteConfig(CommandPaletteConfig& config) {
    auto warn = [](const std::string& message) { std::fprintf(stderr, "Command palette config: %s\n", message.c_str()); };
    auto knownPanel = [](const std::string& panel) {
        if (panel == "MarketPriceForm" || panel == "MovementReadingForm" || panel == "Keybindings" || panel == "FileDialog") return true;
        for (const SectionCommandDef& item : kSectionCommands) if (panel == item.panel) return true;
        for (int i = 0; i < kCommandCount; ++i)
            if (panel == PaletteConfigPanelForScope(kCommands[i].scope)) return true;
        return false;
    };
    auto uniqueAndKnown = [&](std::vector<std::string>& ids, auto findDefinition, const std::string& context) {
        std::vector<std::string> accepted;
        for (const std::string& id : ids) {
            if (PaletteIdIn(accepted, id)) continue;
            if (!findDefinition(id)) { warn("unknown command id '" + id + "' in " + context); continue; }
            accepted.push_back(id);
        }
        ids = std::move(accepted);
    };

    uniqueAndKnown(config.windows, [](const std::string& id) -> const WindowCommandDef* {
        for (const auto& item : kWindowCommands) if (id == item.id) return &item;
        return nullptr;
    }, "[palette].windows");
    for (auto& [panel, ids] : config.sections) {
        if (!knownPanel(panel)) {
            warn("unknown window context '" + panel + "' in sections list");
            ids.clear();
            continue;
        }
        uniqueAndKnown(ids, [&](const std::string& id) -> const SectionCommandDef* {
            for (const auto& item : kSectionCommands) if (id == item.id && panel == item.panel) return &item;
            return nullptr;
        }, "[window." + panel + "].sections");
    }
    auto validateActions = [&](std::vector<std::string>& ids, const std::string& panel, bool global) {
        uniqueAndKnown(ids, [&](const std::string& id) {
            if (global && id == "palette.quit") return true;
            for (int i = 0; i < kCommandCount; ++i) {
                const CommandItem& item = kCommands[i];
                if (item.id == id && (global ? item.scope == CommandScope::Global : ScopeAllowsPalettePanel(item.scope, panel))) return true;
            }
            return false;
        }, global ? "[global].actions" : "[window." + panel + "].actions");
    };
    for (auto& [panel, ids] : config.actions) {
        if (!knownPanel(panel)) {
            warn("unknown window context '" + panel + "' in actions list");
            ids.clear();
            continue;
        }
        validateActions(ids, panel, false);
    }
    validateActions(config.globalActions, "", true);
}

static void LoadCommandPaletteConfig(const fs::path& dataDir) {
    fs::path userConfig = dataDir / "command_palette.toml";
    std::error_code ec;
    bool configExists = fs::exists(userConfig, ec);
    if (!configExists && !ec && !WriteDefaultCommandPaletteConfig(userConfig)) {
        std::fprintf(stderr, "Command palette config: could not create defaults at %s.\n", userConfig.string().c_str());
    }

    std::string error;
    if (!ParseCommandPaletteConfig(userConfig, gCommandPaletteConfig, error)) {
        std::fprintf(stderr, "Command palette config: %s; using built-in defaults.\n", error.c_str());
        gCommandPaletteConfig = DefaultCommandPaletteConfig();
    }
    ValidateCommandPaletteConfig(gCommandPaletteConfig);
}

static void DrawFileDialog(AppState& app) {
    if (!app.showFileDialog) return;
    ImGui::SetNextWindowSize(ImVec2(720, 460), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Select Image##filedialog");
    if (ImGui::Begin("Select Image##filedialog", &app.showFileDialog)) {
        SetFocusedPanel(app, "FileDialog");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape) && !app.showCommandPalette) {
            app.showFileDialog = false;
            ImGui::End();
            return;
        }
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput) {
            if (ImGui::IsKeyPressed(ImGuiKey_L) && ImGui::GetIO().KeyCtrl) app.fileDialogFocusPath = true;
            if (ImGui::IsKeyPressed(ImGuiKey_A) && !ImGui::GetIO().KeyCtrl) { app.fileDialogShowAll = !app.fileDialogShowAll; RefreshFileDialog(app); }
        }

        // Path bar
        if (app.fileDialogFocusPath) { ImGui::SetKeyboardFocusHere(); app.fileDialogFocusPath = false; }
        ImGui::SetNextItemWidth(-120);
        bool pathEntered = ImGui::InputText("##path", app.fileDialogPathBuf, sizeof(app.fileDialogPathBuf), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Go") || pathEntered) {
            fs::path p = Trim(app.fileDialogPathBuf);
            std::error_code ec;
            if (fs::is_directory(p, ec)) { app.fileDialogDir = p; RefreshFileDialog(app); }
            else if (fs::is_regular_file(p, ec)) { app.fileDialogSelected = p.string(); }
        }
        ImGui::SameLine();
        if (ImGui::Button("Up")) {
            if (app.fileDialogDir.has_parent_path()) {
                app.fileDialogDir = app.fileDialogDir.parent_path();
                RefreshFileDialog(app);
            }
        }

        ImGui::Checkbox("Show all files", &app.fileDialogShowAll);
        ImGui::SameLine();
        ImGui::TextDisabled("(%zu items)", app.fileDialogEntries.size());

        auto confirmFile = [&](const std::string& path) {
            app.fileDialogSelected = path;
            if (app.fileDialogTarget == 1) {
                snprintf(app.fCalImagePathBuf, sizeof(app.fCalImagePathBuf), "%s", path.c_str());
                app.fCalImagePath = path;
                app.fCalImageCleared = false;
            } else {
                snprintf(app.fImagePathBuf, sizeof(app.fImagePathBuf), "%s", path.c_str());
                app.fImagePath = path;
            }
            app.showFileDialog = false;
        };

        // List
        if (app.fileDialogFocusList) { ImGui::SetNextWindowFocus(); app.fileDialogFocusList = false; }
        ImGui::BeginChild("##filelist", ImVec2(0, -70), true);
        bool listFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_RootWindow);

        // Vim-style / arrow navigation when list area is focused and no text input active
        bool textActive = ImGui::IsAnyItemActive() && ImGui::GetIO().WantTextInput;
        if (listFocused && !textActive) {
            if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                if (!app.fileDialogEntries.empty()) app.fileDialogSelection = std::min(app.fileDialogSelection + 1, (int)app.fileDialogEntries.size() - 1);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                if (!app.fileDialogEntries.empty()) app.fileDialogSelection = std::max(app.fileDialogSelection - 1, 0);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G) && !ImGui::GetIO().KeyShift) {
                app.fileDialogSelection = 0;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G) && ImGui::GetIO().KeyShift) {
                if (!app.fileDialogEntries.empty()) app.fileDialogSelection = (int)app.fileDialogEntries.size() - 1;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_H) || ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) {
                if (app.fileDialogDir.has_parent_path()) { app.fileDialogDir = app.fileDialogDir.parent_path(); RefreshFileDialog(app); }
            }
            if ((ImGui::IsKeyPressed(ImGuiKey_L) || ImGui::IsKeyPressed(ImGuiKey_RightArrow))
                && app.fileDialogSelection >= 0 && app.fileDialogSelection < (int)app.fileDialogEntries.size()) {
                auto& e = app.fileDialogEntries[app.fileDialogSelection];
                std::error_code ec;
                if (e.is_directory(ec)) { app.fileDialogDir = e.path(); RefreshFileDialog(app); }
                else { app.fileDialogSelected = e.path().string(); }
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Enter)
                && app.fileDialogSelection >= 0 && app.fileDialogSelection < (int)app.fileDialogEntries.size()) {
                auto& e = app.fileDialogEntries[app.fileDialogSelection];
                std::error_code ec;
                if (e.is_directory(ec)) { app.fileDialogDir = e.path(); RefreshFileDialog(app); }
                else { confirmFile(e.path().string()); }
            }
        }
        if (!app.showFileDialog) { ImGui::EndChild(); ImGui::End(); return; }

        // Parent entry
        if (ImGui::Selectable(".. (parent)", false)) {
            if (app.fileDialogDir.has_parent_path()) { app.fileDialogDir = app.fileDialogDir.parent_path(); RefreshFileDialog(app); }
        }

        for (int i = 0; i < (int)app.fileDialogEntries.size(); ++i) {
            auto& e = app.fileDialogEntries[i];
            std::error_code ec;
            bool isDir = e.is_directory(ec);
            std::string name = isDir ? ("[D] " + e.path().filename().string()) : ("    " + e.path().filename().string());
            bool selected = (app.fileDialogSelection == i);
            if (ImGui::Selectable(name.c_str(), selected)) {
                app.fileDialogSelection = i;
                if (isDir) {
                    app.fileDialogDir = e.path();
                    RefreshFileDialog(app);
                } else {
                    app.fileDialogSelected = e.path().string();
                }
            }
            if (selected && ImGui::IsWindowAppearing()) ImGui::SetScrollHereY(0.5f);
            if (selected && (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_K) ||
                             ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow))) {
                ImGui::SetScrollHereY(0.5f);
            }
            // Double-click to enter/open
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                if (isDir) { app.fileDialogDir = e.path(); RefreshFileDialog(app); }
                else { confirmFile(e.path().string()); }
            }
            if (!app.showFileDialog) break;
        }
        ImGui::EndChild();
        if (!app.showFileDialog) { ImGui::End(); return; }

        // Selected path
        ImGui::Text("Selected:");
        ImGui::SameLine();
        ImGui::TextWrapped("%s", app.fileDialogSelected.empty() ? "(none)" : app.fileDialogSelected.c_str());

        if (ImGui::Button("Open")) {
            if (!app.fileDialogSelected.empty()) {
                confirmFile(app.fileDialogSelected);
            } else if (app.fileDialogSelection >= 0 && app.fileDialogSelection < (int)app.fileDialogEntries.size()) {
                auto& e = app.fileDialogEntries[app.fileDialogSelection];
                std::error_code ec;
                if (!e.is_directory(ec)) confirmFile(e.path().string());
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel##fd")) {
            app.showFileDialog = false;
        }
    }
    ImGui::End();
}

static void SubmitWatchForm(AppState& app) {
    if (!app.showAddWatch) return;
    if (app.fImagePath.empty() && Trim(app.fImagePathBuf).size() > 0) {
        app.fImagePath = Trim(app.fImagePathBuf);
    }
    SaveWatchForm(app);
}

static void DrawAddWatchWindow(AppState& app) {
    if (!app.showAddWatch) return;
    ImGui::SetNextWindowSize(ImVec2(580, 640), ImGuiCond_FirstUseEver);
    const char* title = app.editing ? "Edit Watch###AddWatch" : "Add Watch###AddWatch";
    ApplyPendingFocus(app, "AddWatch");
    if (ImGui::Begin(title, &app.showAddWatch)) {
        SetFocusedPanel(app, "AddWatch");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !app.showFileDialog && !app.showCalibrePicker && !app.showCommandPalette && !app.showCalibreForm && GImGui->OpenPopupStack.empty()) {
            if (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                app.showAddWatch = false;
                ClearForm(app);
                ImGui::End();
                return;
            }
            if (ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
                ConsumeNavActivation();
                SubmitWatchForm(app);
                if (!app.showAddWatch) { ImGui::End(); return; }
            }
            if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_B) && !app.showCalibrePicker) {
                OpenFileDialog(app, 0);
            }
            if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K) && !app.showCalibrePicker) {
                OpenCalibrePicker(app);
            }
        }
        if (app.formFocusBrand) {
            ImGui::SetKeyboardFocusHere();
            app.formFocusBrand = false;
        }
        ImGui::InputText("Brand", app.fBrand, sizeof(app.fBrand));
        ImGui::InputText("Model", app.fModel, sizeof(app.fModel));
        ImGui::InputText("Reference", app.fReference, sizeof(app.fReference));
        ImGui::Checkbox("Wishlist", &app.fWishlist);
        ImGui::InputText("Paid Price", app.fPaidPrice, sizeof(app.fPaidPrice));
        ImGui::SameLine();
        ImGui::TextDisabled("(optional)");
        ImGui::InputText("Purchase Date", app.fPurchaseDate, sizeof(app.fPurchaseDate));
        ImGui::SameLine();
        ImGui::TextDisabled("(optional, YYYY-MM-DD)");
        ImGui::InputText("Resale Price", app.fResalePrice, sizeof(app.fResalePrice));
        ImGui::SameLine();
        ImGui::TextDisabled("(optional estimate)");
        ImGui::InputText("Style", app.fStyle, sizeof(app.fStyle));
        ImGui::SameLine();
        ImGui::TextDisabled("(e.g. Dress, Sport, Diver)");
        if (ImGui::BeginCombo("Movement Type", app.fMovementType[0] ? app.fMovementType : "Select...")) {
            for (int i = 0; i < kMovementTypeCount; ++i) {
                bool isSel = (strcmp(app.fMovementType, kMovementTypes[i]) == 0);
                if (ImGui::Selectable(kMovementTypes[i], isSel)) {
                    snprintf(app.fMovementType, sizeof(app.fMovementType), "%s", kMovementTypes[i]);
                }
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::TextUnformatted("Movement Caliber");
        ImGui::SameLine();
        if (!app.fCaliberId.empty() && FindCalibre(app, app.fCaliberId)) {
            ImGui::TextDisabled("(linked to Calibre Database)");
        } else {
            ImGui::TextDisabled("(ad-hoc text, or pick from DB - Ctrl+K)");
        }
        Calibre* linkedCal = FindCalibre(app, app.fCaliberId);
        float calBtnW = ImGui::CalcTextSize("From DB...").x + ImGui::GetStyle().FramePadding.x * 2.0f;
        float unlinkBtnW = linkedCal ? (ImGui::CalcTextSize("Unlink").x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x) : 0.0f;
        ImGui::SetNextItemWidth(std::max(100.0f, ImGui::GetContentRegionAvail().x - calBtnW - unlinkBtnW - ImGui::GetStyle().ItemSpacing.x));
        if (ImGui::InputTextWithHint("##fCaliber", "Caliber e.g. NH35A, 3135, ETA 2824-2", app.fCaliber, sizeof(app.fCaliber))) {
            // Manual typing switches to ad-hoc caliber text
            app.fCaliberId.clear();
        }
        ImGui::SameLine();
        if (ImGui::Button("From DB...##pickcal")) OpenCalibrePicker(app);
        if (linkedCal) {
            ImGui::SameLine();
            if (ImGui::Button("Unlink##unlinkcal")) {
                app.fCaliberId.clear();
                SetStatus(app, "Calibre unlinked; using ad-hoc text.");
            }
            ImGui::TextDisabled("%s", CalibreListLabel(*linkedCal).c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("Open in DB##openlinkedcal")) {
                ShowCalibreInDatabase(app, linkedCal->id);
            }
        }
        ImGui::InputText("Case Size", app.fCaseSize, sizeof(app.fCaseSize));
        ImGui::InputText("Case Height", app.fCaseHeight, sizeof(app.fCaseHeight));
        ImGui::InputText("Lug to Lug", app.fLugToLug, sizeof(app.fLugToLug));
        ImGui::InputText("Lug Width", app.fLugWidth, sizeof(app.fLugWidth));
        ImGui::InputText("Crystal", app.fCrystal, sizeof(app.fCrystal));
        ImGui::InputText("Water Resistance", app.fWaterResistance, sizeof(app.fWaterResistance));
        if (IsBatteryMovementType(app.fMovementType)) {
            ImGui::InputText("Battery", app.fBattery, sizeof(app.fBattery));
            ImGui::InputText("Battery Change Date", app.fBatteryDate, sizeof(app.fBatteryDate));
            ImGui::SameLine();
            ImGui::TextDisabled("(YYYY-MM-DD)");
        } else {
            ImGui::InputText("Last Service Date", app.fServiceDate, sizeof(app.fServiceDate));
            ImGui::SameLine();
            ImGui::TextDisabled("(YYYY-MM-DD)");
        }
        ImGui::InputTextMultiline("Notes", app.fNotes, sizeof(app.fNotes), ImVec2(-1, 100));

        ImGui::Separator();
        ImGui::Text("Image");
        if (!app.fExistingImage.empty() && app.fImagePath.empty()) {
            ImGui::TextWrapped("Current: %s", app.fExistingImage.c_str());
        }
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 160);
        ImGui::InputText("##ImagePath", app.fImagePathBuf, sizeof(app.fImagePathBuf));
        ImGui::SameLine();
        if (ImGui::Button("Browse...")) {
            OpenFileDialog(app, 0);
        }
        ImGui::SameLine();
        if (ImGui::Button("Use Path")) {
            app.fImagePath = Trim(app.fImagePathBuf);
            if (app.fImagePath.empty()) SetStatus(app, "No image path entered.");
            else SetStatus(app, "Image path set.");
        }
        ImGui::TextDisabled("Browse or paste a path. Image is copied into data/images and embedded in the data file on save.");

        if (!app.fImagePath.empty()) {
            ImGui::TextWrapped("Selected: %s", app.fImagePath.c_str());
        }
        UpdateWatchImagePreview(app);
        if (app.fImagePreviewTexture && app.fImagePreviewWidth > 0 && app.fImagePreviewHeight > 0) {
            ImGui::TextUnformatted("Preview");
            float scale = std::min(180.0f / (float)app.fImagePreviewWidth, 140.0f / (float)app.fImagePreviewHeight);
            ImVec2 previewSize((float)app.fImagePreviewWidth * scale, (float)app.fImagePreviewHeight * scale);
            ImGui::Image((ImTextureID)(intptr_t)app.fImagePreviewTexture, previewSize);
        } else if (app.fImagePreviewFailed) {
            ImGui::TextDisabled("Image preview unavailable (file unreadable or unsupported format).");
        }

        ImGui::Separator();
        if (ImGui::Button(app.editing ? "Save Changes" : "Add to Collection")) {
            SubmitWatchForm(app);
            if (!app.showAddWatch) { ImGui::End(); return; }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            app.showAddWatch = false;
            ClearForm(app);
        }
    }
    ImGui::End();
}

static void CalibreDetailRow(const char* label, const std::string& value) {
    if (value.empty()) return;
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextDisabled("%s", label);
    ImGui::TableNextColumn();
    ImGui::TextWrapped("%s", value.c_str());
}

static void DrawCalibreImageFit(const Calibre& c, float maxW, float maxH) {
    if (!c.texture || c.imageWidth <= 0 || c.imageHeight <= 0) return;
    float scale = std::min(maxW / (float)c.imageWidth, maxH / (float)c.imageHeight);
    float dispW = std::max(1.0f, (float)c.imageWidth * scale);
    float dispH = std::max(1.0f, (float)c.imageHeight * scale);
    ImGui::Image((ImTextureID)(intptr_t)c.texture, ImVec2(dispW, dispH));
}

static void DrawCalibreDatabaseWindow(AppState& app) {
    if (!app.showCalibreDatabase) {
        ClosePopupByNameIfOpen("Confirm Delete Calibre");
        return;
    }
    if (app.calibreTypeFilter < 0 || app.calibreTypeFilter > kMovementTypeCount) app.calibreTypeFilter = 0;
    std::vector<int> filtered = FilteredCalibreIndices(app, Trim(app.calibreFilter), app.calibreTypeFilter);

    ImGui::SetNextWindowSize(ImVec2(1140, 720), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Calibre Database");
    if (ImGui::Begin("Calibre Database", &app.showCalibreDatabase)) {
        SetFocusedPanel(app, "CalibreDatabase");
        bool modalsClear = !app.showFileDialog && !app.showCalibreForm && !app.showCalibrePicker
            && !app.showCommandPalette && GImGui->OpenPopupStack.empty();

        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && modalsClear) {
            if (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
                app.showCalibreDatabase = false;
                app.calibreRequestDeleteConfirm = false;
                ImGui::End();
                return;
            }
            if (!ImGui::GetIO().WantTextInput) {
                int pos = -1;
                for (int i = 0; i < (int)filtered.size(); ++i)
                    if (app.calibres[filtered[i]].id == app.selectedCalibreId) { pos = i; break; }
                if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                    if (!filtered.empty()) {
                        int next = (pos < 0) ? 0 : std::min(pos + 1, (int)filtered.size() - 1);
                        app.selectedCalibreId = app.calibres[filtered[next]].id;
                    }
                } else if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                    if (!filtered.empty()) {
                        int next = (pos < 0) ? 0 : std::max(pos - 1, 0);
                        app.selectedCalibreId = app.calibres[filtered[next]].id;
                    }
                } else if (ImGui::IsKeyPressed(ImGuiKey_G) && !ImGui::GetIO().KeyShift) {
                    if (!filtered.empty()) app.selectedCalibreId = app.calibres[filtered.front()].id;
                } else if (ImGui::IsKeyPressed(ImGuiKey_G) && ImGui::GetIO().KeyShift) {
                    if (!filtered.empty()) app.selectedCalibreId = app.calibres[filtered.back()].id;
                } else if (ImGui::IsKeyPressed(ImGuiKey_Slash)) {
                    app.calibreFocusFilter = true;
                } else if (ImGui::IsKeyPressed(ImGuiKey_N)) {
                    OpenAddCalibreForm(app);
                } else if (pos >= 0) {
                    if (ImGui::IsKeyPressed(ImGuiKey_E)) {
                        OpenEditCalibreForm(app, filtered[pos]);
                    } else if (ImGui::IsKeyPressed(ImGuiKey_X) || ImGui::IsKeyPressed(ImGuiKey_Delete)) {
                        app.calibreRequestDeleteConfirm = true;
                    }
                }
            }
        }

        // Toolbar
        if (ImGui::Button("Add Calibre")) OpenAddCalibreForm(app);
        ImGui::SameLine();
        int selCalIdx = FindCalibreIndex(app, app.selectedCalibreId);
        if (selCalIdx >= 0 && std::find(filtered.begin(), filtered.end(), selCalIdx) == filtered.end()) selCalIdx = -1;
        if (selCalIdx < 0) ImGui::BeginDisabled();
        if (ImGui::Button("Edit##caldb")) OpenEditCalibreForm(app, selCalIdx);
        ImGui::SameLine();
        if (ImGui::Button("Delete##caldb")) app.calibreRequestDeleteConfirm = true;
        ImGui::SameLine();
        if (ImGui::Button("New Watch with Calibre##caldb")) {
            OpenAddWatch(app);
            ApplyCalibreToWatchForm(app, selCalIdx);
        }
        if (selCalIdx < 0) ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::TextDisabled("j/k navigate, e edit, n new, / filter");

        // Filter row
        float clearW = ImGui::CalcTextSize("Clear").x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
        float typeW = 170.0f + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetNextItemWidth(std::max(80.0f, ImGui::GetContentRegionAvail().x - clearW - typeW - 110.0f));
        if (app.calibreFocusFilter) { ImGui::SetKeyboardFocusHere(); app.calibreFocusFilter = false; }
        ImGui::InputTextWithHint("##caldbfilter", "Filter by name, maker, type, specs, complications, notes...", app.calibreFilter, sizeof(app.calibreFilter));
        ImGui::SameLine();
        if (ImGui::Button("Clear##caldbfilter")) app.calibreFilter[0] = '\0';
        ImGui::SameLine();
        const char* typePreview = app.calibreTypeFilter == 0 ? "All Movements" : kMovementTypes[app.calibreTypeFilter - 1];
        ImGui::SetNextItemWidth(170.0f);
        if (ImGui::BeginCombo("##caldbtype", typePreview)) {
            if (ImGui::Selectable("All Movements", app.calibreTypeFilter == 0)) app.calibreTypeFilter = 0;
            for (int i = 0; i < kMovementTypeCount; ++i) {
                bool isSel = (app.calibreTypeFilter == i + 1);
                if (ImGui::Selectable(kMovementTypes[i], isSel)) app.calibreTypeFilter = i + 1;
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(%zu of %zu)", filtered.size(), app.calibres.size());

        ImGui::Separator();

        // Keep selection valid / auto-select first filtered item
        selCalIdx = FindCalibreIndex(app, app.selectedCalibreId);
        if ((selCalIdx < 0 || std::find(filtered.begin(), filtered.end(), selCalIdx) == filtered.end()) && !filtered.empty()) {
            selCalIdx = filtered.front();
            app.selectedCalibreId = app.calibres[selCalIdx].id;
        }

        std::vector<int> watchCounts(app.calibres.size(), 0);
        for (const auto& w : app.watches) {
            int ci = FindCalibreIndex(app, w.caliberId);
            if (ci >= 0) watchCounts[ci]++;
        }

        // Left: table of calibres
        ImGuiTableFlags leftFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY
            | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable;
        if (ImGui::BeginTable("##caldblist", 4, leftFlags, ImVec2(420, 0))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Calibre", ImGuiTableColumnFlags_WidthStretch, 1.3f);
            ImGui::TableSetupColumn("Maker", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 82.0f);
            ImGui::TableSetupColumn("Watches", ImGuiTableColumnFlags_WidthFixed, 52.0f);
            ImGui::TableHeadersRow();
            for (int ci : filtered) {
                const Calibre& c = app.calibres[ci];
                bool isSel = (app.selectedCalibreId == c.id);
                ImGui::PushID(c.id.c_str());
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                std::string rowLabel = (c.name.empty() ? "(unnamed)" : c.name) + "##row";
                if (ImGui::Selectable(rowLabel.c_str(), isSel, ImGuiSelectableFlags_SpanAllColumns)) {
                    app.selectedCalibreId = c.id;
                    selCalIdx = ci;
                }
                if (modalsClear && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                    app.selectedCalibreId = c.id;
                    OpenEditCalibreForm(app, ci);
                }
                if (isSel && modalsClear && !ImGui::GetIO().WantTextInput &&
                    (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_K) ||
                     ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow))) {
                    ImGui::SetScrollHereY(0.5f);
                }
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(c.manufacturer.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(c.movementType.c_str());
                ImGui::TableNextColumn();
                if (watchCounts[ci] > 0) ImGui::Text("%d", watchCounts[ci]);
                else ImGui::TextDisabled("-");
                ImGui::PopID();
            }
            ImGui::EndTable();
        } else {
            // Keep table scroll child height if BeginTable returned false
        }
        ImGui::SameLine();

        // Right: detail pane
        FocusPaletteSectionChild(app, "CalibreDatabase/Details");
        ImGui::BeginChild("##caldetails", ImVec2(0, 0), true);
        selCalIdx = FindCalibreIndex(app, app.selectedCalibreId);
        if (selCalIdx >= 0 && std::find(filtered.begin(), filtered.end(), selCalIdx) == filtered.end()) selCalIdx = -1;
        if (selCalIdx < 0) {
            if (app.calibres.empty()) {
                ImGui::TextDisabled("The Calibre Database is empty.");
                ImGui::TextDisabled("Store movement reference data and images here, then pick calibres when adding watches.");
                ImGui::Spacing();
                if (ImGui::Button("Add First Calibre")) OpenAddCalibreForm(app);
            } else {
                ImGui::TextDisabled("No calibres match the current filter.");
            }
        } else {
            const Calibre& c = app.calibres[selCalIdx];
            ImGui::Text("%s", c.name.c_str());
            if (!c.manufacturer.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("- %s", c.manufacturer.c_str());
            }
            if (!c.movementType.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("[%s]", c.movementType.c_str());
            }

            if (ImGui::Button("Edit##caldet")) OpenEditCalibreForm(app, selCalIdx);
            ImGui::SameLine();
            if (ImGui::Button("New Watch##caldet")) {
                OpenAddWatch(app);
                ApplyCalibreToWatchForm(app, selCalIdx);
            }
            ImGui::SameLine();
            if (ImGui::Button("Copy Name##caldet")) {
                ImGui::SetClipboardText(c.name.c_str());
                SetStatus(app, "Copied calibre name to clipboard.");
            }
            ImGui::Separator();

            if (ImGui::BeginTable("##caldetsplit", 2, ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn("specs", ImGuiTableColumnFlags_WidthStretch, 1.35f);
                ImGui::TableSetupColumn("img", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                if (ImGui::BeginTable("##calspecs", 2, ImGuiTableFlags_SizingStretchProp)) {
                    ImGui::TableSetupColumn("k", ImGuiTableColumnFlags_WidthFixed, 125.0f);
                    ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch);
                    CalibreDetailRow("Aliases / Base", c.aliases);
                    CalibreDetailRow("Movement Type", c.movementType);
                    CalibreDetailRow("Origin", c.origin);
                    CalibreDetailRow("Production Years", c.productionYears);
                    CalibreDetailRow("Diameter", c.diameter);
                    CalibreDetailRow("Height / Thick.", c.height);
                    CalibreDetailRow("Jewels", c.jewels);
                    CalibreDetailRow("Frequency / Beat", c.frequency);
                    CalibreDetailRow("Accuracy", c.accuracy);
                    CalibreDetailRow("Lift Angle", c.liftAngle);
                    CalibreDetailRow("Power / Batt. Life", c.powerReserve);
                    CalibreDetailRow("Winding / Drive", c.winding);
                    CalibreDetailRow("Escapement", c.escapement);
                    CalibreDetailRow("Battery / Cell", c.battery);
                    CalibreDetailRow("Service Interval", c.serviceInterval);
                    ImGui::EndTable();
                }
                if (!c.complications.empty()) {
                    ImGui::Spacing();
                    ImGui::TextDisabled("Complications");
                    ImGui::TextWrapped("%s", c.complications.c_str());
                }
                if (!c.features.empty()) {
                    ImGui::Spacing();
                    ImGui::TextDisabled("Features");
                    ImGui::TextWrapped("%s", c.features.c_str());
                }
                if (!c.extraSpecs.empty()) {
                    ImGui::Spacing();
                    ImGui::TextDisabled("Additional Specs");
                    ImGui::TextWrapped("%s", c.extraSpecs.c_str());
                }
                if (!c.notes.empty()) {
                    ImGui::Spacing();
                    ImGui::TextDisabled("Notes");
                    ImGui::TextWrapped("%s", c.notes.c_str());
                }

                ImGui::TableNextColumn();
                if (c.texture && c.imageWidth > 0 && c.imageHeight > 0) {
                    float availW = std::max(60.0f, ImGui::GetContentRegionAvail().x - 10.0f);
                    DrawCalibreImageFit(c, availW, 380.0f);
                    ImGui::TextDisabled("%dx%d  |  %s", c.imageWidth, c.imageHeight, c.imagePath.c_str());
                } else if (!c.imagePath.empty()) {
                    ImGui::TextDisabled("Image file missing:\n%s", c.imagePath.c_str());
                } else {
                    ImGui::TextDisabled("No image stored for this calibre.");
                    ImGui::TextDisabled("Use Edit to attach movement photos or diagrams.");
                }
                ImGui::EndTable();
            }

            // Watches using this calibre
            ImGui::Spacing();
            ImGui::SeparatorText("Watches Using This Calibre");
            std::vector<int> linkedWatches, adHocMatches;
            for (int i = 0; i < (int)app.watches.size(); ++i) {
                const Watch& w = app.watches[i];
                if (w.caliberId == c.id) linkedWatches.push_back(i);
                else if (w.caliberId.empty() && !c.name.empty() && ToLower(Trim(w.caliber)) == ToLower(Trim(c.name)))
                    adHocMatches.push_back(i);
            }
            if (linkedWatches.empty()) {
                ImGui::TextDisabled("No watches are linked to this calibre yet.");
            } else {
                for (int wi : linkedWatches) {
                    std::string lbl = WatchLabel(app.watches[wi]) + "##calw" + app.watches[wi].id;
                    if (ImGui::TextLink(lbl.c_str())) {
                        app.selectedIndex = wi;
                        app.showCollection = true;
                        RequestFocus(app, "Collection");
                    }
                    ImGui::SameLine();
                    ImGui::TextDisabled("(%s)", app.watches[wi].movement.empty() ? "-" : app.watches[wi].movement.c_str());
                }
            }
            if (!adHocMatches.empty()) {
                ImGui::TextDisabled("%d watch(es) have matching ad-hoc caliber text \"%s\".", (int)adHocMatches.size(), c.name.c_str());
                ImGui::SameLine();
                if (ImGui::SmallButton("Link Them")) {
                    for (int wi : adHocMatches) app.watches[wi].caliberId = c.id;
                    SaveCollection(app);
                    SetStatus(app, "Linked matching ad-hoc watches to " + c.name + ".");
                }
            }
        }
        ImGui::EndChild();

        // Delete confirmation modal
        if (app.calibreRequestDeleteConfirm) {
            if (FindCalibreIndex(app, app.selectedCalibreId) >= 0) ImGui::OpenPopup("Confirm Delete Calibre");
            app.calibreRequestDeleteConfirm = false;
        }
        if (ImGui::BeginPopupModal("Confirm Delete Calibre", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
            int di = FindCalibreIndex(app, app.selectedCalibreId);
            if (di < 0) {
                ImGui::CloseCurrentPopup();
            } else {
                const Calibre& dc = app.calibres[di];
                int linkedCount = 0;
                for (const auto& w : app.watches) if (w.caliberId == dc.id) linkedCount++;
                ImGui::TextWrapped("Delete calibre \"%s\" from the Calibre Database?", dc.name.c_str());
                if (linkedCount > 0)
                    ImGui::TextWrapped("%d linked watch(es) will keep their caliber text as ad-hoc values.", linkedCount);
                ImGui::TextUnformatted("This cannot be undone.");
                ImGui::Separator();
                bool modalFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
                ImGuiID cancelBtnId = ImGui::GetID("Cancel##confirmcaldel");
                bool focusOnCancel = (ImGui::GetCurrentContext()->NavId == cancelBtnId);
                bool acceptKey = modalFocused && !ImGui::IsWindowAppearing() && !focusOnCancel &&
                    ImGui::IsKeyPressed(ImGuiKey_Enter, false) && !ImGui::GetIO().WantTextInput;
                if (ImGui::Button("Delete##confirmcaldel", ImVec2(120, 0)) || acceptKey) {
                    int delIdx = FindCalibreIndex(app, app.selectedCalibreId);
                    if (delIdx >= 0) DeleteCalibre(app, delIdx);
                    ImGui::CloseCurrentPopup();
                    RequestFocus(app, "Calibre Database");
                }
                ImGui::SameLine();
                bool cancelKey = modalFocused && !ImGui::IsWindowAppearing() && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
                if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
                if (ImGui::Button("Cancel##confirmcaldel", ImVec2(120, 0)) || cancelKey) {
                    ImGui::CloseCurrentPopup();
                    RequestFocus(app, "Calibre Database");
                }
            }
            ImGui::EndPopup();
        }
    } else {
        ClosePopupByNameIfOpen("Confirm Delete Calibre");
    }
    ImGui::End();
}

static void DrawCalibreFormWindow(AppState& app) {
    if (!app.showCalibreForm) return;
    ImGui::SetNextWindowSize(ImVec2(680, 780), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "CalibreForm");
    const char* title = app.editingCalibre ? "Edit Calibre###CalibreForm" : "Add Calibre###CalibreForm";
    if (ImGui::Begin(title, &app.showCalibreForm)) {
        SetFocusedPanel(app, "CalibreForm");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !app.showFileDialog && !app.showCommandPalette && !app.showCalibrePicker && GImGui->OpenPopupStack.empty()) {
            if (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                CloseCalibreFormAndFocus(app);
                ImGui::End();
                return;
            }
            if (ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
                ConsumeNavActivation();
                SubmitCalibreForm(app);
                if (!app.showCalibreForm) { ImGui::End(); return; }
            }
            if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_B, false)) {
                OpenFileDialog(app, 1);
            }
        }

        auto calInput = [](const char* label, char* buf, size_t size, const char* hint = nullptr) {
            if (hint) {
                ImGui::SetNextItemWidth(std::max(140.0f, ImGui::GetContentRegionAvail().x * 0.55f));
                ImGui::InputText(label, buf, size);
                ImGui::SameLine();
                ImGui::TextDisabled("%s", hint);
            } else {
                ImGui::SetNextItemWidth(-1);
                ImGui::InputText(label, buf, size);
            }
        };

        ImGui::SeparatorText("Identification");
        if (app.calibreFocusName) { ImGui::SetKeyboardFocusHere(); app.calibreFocusName = false; }
        calInput("Caliber Name / No.##cal", app.fCalName, sizeof(app.fCalName), "(e.g. NH35A, Cal. 3135)");
        calInput("Manufacturer / Maker##cal", app.fCalManufacturer, sizeof(app.fCalManufacturer), "(e.g. Seiko, ETA, Rolex)");
        ImGui::SetNextItemWidth(std::max(140.0f, ImGui::GetContentRegionAvail().x * 0.55f));
        const char* mtPreview = app.fCalMovementType[0] ? app.fCalMovementType : "(Unspecified)";
        if (ImGui::BeginCombo("Movement Type##cal", mtPreview)) {
            if (ImGui::Selectable("(Unspecified)", app.fCalMovementType[0] == '\0'))
                app.fCalMovementType[0] = '\0';
            for (int i = 0; i < kMovementTypeCount; ++i) {
                bool isSel = (strcmp(app.fCalMovementType, kMovementTypes[i]) == 0);
                if (ImGui::Selectable(kMovementTypes[i], isSel))
                    snprintf(app.fCalMovementType, sizeof(app.fCalMovementType), "%s", kMovementTypes[i]);
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        calInput("Aliases / Equivalents##cal", app.fCalAliases, sizeof(app.fCalAliases), "(base calibre, related models)");
        calInput("Origin##cal", app.fCalOrigin, sizeof(app.fCalOrigin), "(country of design / manufacture)");
        calInput("Production Years##cal", app.fCalProductionYears, sizeof(app.fCalProductionYears), "(e.g. 1977-present)");

        ImGui::SeparatorText("Dimensions, Performance & Construction");
        calInput("Diameter##cal", app.fCalDiameter, sizeof(app.fCalDiameter), "(e.g. 27.3 mm)");
        calInput("Height / Thickness##cal", app.fCalHeight, sizeof(app.fCalHeight), "(e.g. 5.3 mm)");
        calInput("Jewels##cal", app.fCalJewels, sizeof(app.fCalJewels), "(e.g. 24)");
        calInput("Frequency / Beat Rate##cal", app.fCalFrequency, sizeof(app.fCalFrequency), "(e.g. 21600 vph / 3 Hz, 32768 Hz)");
        calInput("Accuracy##cal", app.fCalAccuracy, sizeof(app.fCalAccuracy), "(e.g. -20/+40 s/day, +/-15 s/mo)");
        calInput("Lift Angle##cal", app.fCalLiftAngle, sizeof(app.fCalLiftAngle), "(degrees, for timegrapher)");
        calInput("Power Reserve / Battery Life##cal", app.fCalPowerReserve, sizeof(app.fCalPowerReserve), "(e.g. 41 h, 10 years)");
        calInput("Winding / Drive##cal", app.fCalWinding, sizeof(app.fCalWinding), "(manual, bidirectional rotor, quartz stepper...)");
        calInput("Escapement / Regulation##cal", app.fCalEscapement, sizeof(app.fCalEscapement), "(e.g. Swiss lever, free-sprung balance)");
        calInput("Battery / Cell##cal", app.fCalBattery, sizeof(app.fCalBattery), "(for quartz/solar, e.g. SR626SW, MT920)");
        calInput("Service Interval##cal", app.fCalServiceInterval, sizeof(app.fCalServiceInterval), "(e.g. 5-7 years)");

        ImGui::SeparatorText("Complications, Features & Notes");
        ImGui::InputTextMultiline("Complications##cal", app.fCalComplications, sizeof(app.fCalComplications), ImVec2(-1, 60));
        ImGui::InputTextMultiline("Features##cal", app.fCalFeatures, sizeof(app.fCalFeatures), ImVec2(-1, 60));
        ImGui::InputTextMultiline("Extra Specs##cal", app.fCalExtraSpecs, sizeof(app.fCalExtraSpecs), ImVec2(-1, 70));
        ImGui::SameLine();
        ImGui::TextDisabled("(any other specs)");
        ImGui::InputTextMultiline("Notes##cal", app.fCalNotes, sizeof(app.fCalNotes), ImVec2(-1, 80));

        ImGui::SeparatorText("Image");
        if (!app.fCalExistingImage.empty() && !app.fCalImageCleared) {
            ImGui::Text("Current: %s", app.fCalExistingImage.c_str());
            if (app.fCalImagePath.empty() && app.fCalEditingId.size() > 0) {
                Calibre* existing = FindCalibre(app, app.fCalEditingId);
                if (existing && existing->texture && existing->imageWidth > 0 && existing->imageHeight > 0) {
                    DrawCalibreImageFit(*existing, std::max(80.0f, ImGui::GetContentRegionAvail().x - 20.0f), 160.0f);
                }
            }
        }
        ImGui::SetNextItemWidth(std::max(80.0f, ImGui::GetContentRegionAvail().x - 230.0f));
        ImGui::InputText("##CalImagePath", app.fCalImagePathBuf, sizeof(app.fCalImagePathBuf));
        ImGui::SameLine();
        if (ImGui::Button("Browse...##calimg")) OpenFileDialog(app, 1);
        ImGui::SameLine();
        if (ImGui::Button("Use Path##calimg")) {
            app.fCalImagePath = Trim(app.fCalImagePathBuf);
            app.fCalImageCleared = false;
            if (app.fCalImagePath.empty()) SetStatus(app, "No image path entered.");
            else SetStatus(app, "Calibre image path set.");
        }
        ImGui::SameLine();
        if (ImGui::Button("Clear##calimg")) {
            app.fCalImageCleared = true;
            app.fCalImagePath.clear();
            memset(app.fCalImagePathBuf, 0, sizeof(app.fCalImagePathBuf));
        }
        ImGui::TextDisabled("Browse or paste a path. Image is copied into data/images and embedded on save.");
        if (!app.fCalImagePath.empty()) ImGui::TextWrapped("Selected: %s", app.fCalImagePath.c_str());

        ImGui::Separator();
        if (ImGui::Button(app.editingCalibre ? "Save Changes##calform" : "Add Calibre##calform")) {
            SubmitCalibreForm(app);
            if (!app.showCalibreForm) { ImGui::End(); return; }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel##calform")) {
            CloseCalibreFormAndFocus(app);
            ImGui::End();
            return;
        }
        ImGui::SameLine();
        ImGui::TextDisabled("Ctrl+Enter save, Ctrl+B image, Esc cancel");
    }
    ImGui::End();
}

static void DrawCalibrePickerWindow(AppState& app) {
    if (!app.showCalibrePicker) {
        ClosePopupByNameIfOpen("Pick Calibre");
        return;
    }
    ImGui::OpenPopup("Pick Calibre");
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(800, 540), ImGuiCond_Appearing);

    if (ImGui::BeginPopupModal("Pick Calibre", &app.showCalibrePicker, ImGuiWindowFlags_NoMove)) {
        bool paletteOpen = app.showCommandPalette;

        std::vector<int> filtered = FilteredCalibreIndices(app, Trim(app.calibrePickerFilter), 0);
        app.calibrePickerSelection = std::clamp(app.calibrePickerSelection, 0, std::max(0, (int)filtered.size() - 1));

        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !paletteOpen && !app.showFileDialog) {
            app.showCalibrePicker = false;
            ImGui::CloseCurrentPopup();
            RequestFocus(app, "AddWatch");
            ImGui::EndPopup();
            return;
        }

        if (ImGui::IsWindowAppearing() || app.calibrePickerFocusFilter) {
            ImGui::SetKeyboardFocusHere();
            app.calibrePickerFocusFilter = false;
        }
        float clearW = ImGui::CalcTextSize("Clear").x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetNextItemWidth(std::max(100.0f, ImGui::GetContentRegionAvail().x - clearW));
        bool enterPressed = ImGui::InputTextWithHint("##calpickfilter", "Search calibres (name, maker, type, aliases, specs)...",
            app.calibrePickerFilter, sizeof(app.calibrePickerFilter), ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Clear##calpickfilter")) {
            app.calibrePickerFilter[0] = '\0';
            app.calibrePickerFocusFilter = true;
        }

        // Recompute after Clear / typing and clamp selection
        filtered = FilteredCalibreIndices(app, Trim(app.calibrePickerFilter), 0);
        app.calibrePickerSelection = std::clamp(app.calibrePickerSelection, 0, std::max(0, (int)filtered.size() - 1));

        bool textActive = ImGui::GetIO().WantTextInput;
        if (!paletteOpen) {
            if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false) || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_N, false)))
                app.calibrePickerSelection = std::min(app.calibrePickerSelection + 1, std::max(0, (int)filtered.size() - 1));
            if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false) || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_P, false)))
                app.calibrePickerSelection = std::max(app.calibrePickerSelection - 1, 0);
            if (!textActive) {
                if (ImGui::IsKeyPressed(ImGuiKey_J, false)) app.calibrePickerSelection = std::min(app.calibrePickerSelection + 1, std::max(0, (int)filtered.size() - 1));
                if (ImGui::IsKeyPressed(ImGuiKey_K, false)) app.calibrePickerSelection = std::max(app.calibrePickerSelection - 1, 0);
            }
        }

        auto applyCalibreAtSelection = [&]() {
            if (!app.showCalibrePicker) return;
            if (app.calibrePickerSelection >= 0 && app.calibrePickerSelection < (int)filtered.size()) {
                ApplyCalibreToWatchForm(app, filtered[app.calibrePickerSelection]);
                SetStatus(app, "Selected calibre: " + Trim(app.fCaliber));
            }
            app.showCalibrePicker = false;
            ImGui::CloseCurrentPopup();
            RequestFocus(app, "AddWatch");
        };

        bool modalEnterKey = !enterPressed && ImGui::IsKeyPressed(ImGuiKey_Enter, false) && !paletteOpen &&
            GImGui->NavActivateDownId == 0 && GImGui->OpenPopupStack.Size == 1 &&
            ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        if ((enterPressed || modalEnterKey) && !filtered.empty()) {
            applyCalibreAtSelection();
            if (!app.showCalibrePicker) { ImGui::EndPopup(); return; }
        }

        ImGui::TextDisabled("%zu calibres match. Up/Down + Enter to pick, or double-click a row.", filtered.size());
        ImGui::Separator();

        ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
        if (ImGui::BeginTable("##calpicktable", 4, flags, ImVec2(0, 330))) {
            ImGui::TableSetupColumn("##thumb", ImGuiTableColumnFlags_WidthFixed, 40.0f);
            ImGui::TableSetupColumn("Calibre", ImGuiTableColumnFlags_WidthStretch, 1.3f);
            ImGui::TableSetupColumn("Maker", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 110.0f);
            ImGui::TableHeadersRow();
            for (int pos = 0; pos < (int)filtered.size(); ++pos) {
                const Calibre& c = app.calibres[filtered[pos]];
                bool isSel = (pos == app.calibrePickerSelection);
                ImGui::PushID(c.id.c_str());
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                std::string selLabel = "##pickrow";
                if (ImGui::Selectable(selLabel.c_str(), isSel, ImGuiSelectableFlags_SpanAllColumns)) {
                    app.calibrePickerSelection = pos;
                }
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                    app.calibrePickerSelection = pos;
                    applyCalibreAtSelection();
                    ImGui::PopID();
                    break;
                }
                if (isSel && ImGui::IsWindowAppearing()) ImGui::SetScrollHereY(0.5f);
                if (isSel && (ImGui::IsKeyPressed(ImGuiKey_J, false) || ImGui::IsKeyPressed(ImGuiKey_K, false) ||
                              ImGui::IsKeyPressed(ImGuiKey_UpArrow, false) || ImGui::IsKeyPressed(ImGuiKey_DownArrow, false))) {
                    ImGui::SetScrollHereY(0.5f);
                }
                ImGui::TableNextColumn();
                if (c.texture && c.imageWidth > 0 && c.imageHeight > 0) {
                    DrawCalibreImageFit(c, 28.0f, 26.0f);
                    ImGui::SameLine();
                } else {
                    ImGui::TextDisabled("[ ]");
                    ImGui::SameLine();
                }
                ImGui::TextUnformatted(c.name.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(c.manufacturer.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(c.movementType.c_str());
                ImGui::PopID();
            }
            if (filtered.empty()) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled(app.calibres.empty() ? "No calibres in database yet." : "No calibres match your search.");
            }
            ImGui::EndTable();
        }
        if (!app.showCalibrePicker) { ImGui::EndPopup(); return; }

        ImGui::Separator();
        if (!filtered.empty()) {
            if (ImGui::Button("Use Selected##calpick")) {
                applyCalibreAtSelection();
                if (!app.showCalibrePicker) { ImGui::EndPopup(); return; }
            }
            ImGui::SameLine();
        }
        std::string filterText = Trim(app.calibrePickerFilter);
        if (!filterText.empty() && app.showAddWatch) {
            if (ImGui::Button("Use as Ad-hoc Text##calpick")) {
                snprintf(app.fCaliber, sizeof(app.fCaliber), "%s", filterText.c_str());
                app.fCaliberId.clear();
                app.showCalibrePicker = false;
                ImGui::CloseCurrentPopup();
                RequestFocus(app, "AddWatch");
                SetStatus(app, "Using ad-hoc caliber: " + filterText);
                ImGui::EndPopup();
                return;
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Set Movement Caliber to \"%s\" without linking to DB", filterText.c_str());
            ImGui::SameLine();
        }
        if (ImGui::Button("New Calibre...##calpick")) {
            std::string seedName = filterText;
            std::string seedType = app.showAddWatch ? Trim(app.fMovementType) : std::string();
            app.showCalibrePicker = false;
            ImGui::CloseCurrentPopup();
            OpenAddCalibreForm(app, seedName, seedType);
            app.calibreFormFromPicker = app.showAddWatch;
            ImGui::EndPopup();
            return;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel##calpick")) {
            app.showCalibrePicker = false;
            ImGui::CloseCurrentPopup();
            if (app.showAddWatch) RequestFocus(app, "AddWatch");
            ImGui::EndPopup();
            return;
        }
        ImGui::EndPopup();
    } else {
        app.showCalibrePicker = false;
    }
}

static bool DbRowMatches(const Watch& w, const std::string& q);

static void DrawCollectionWindow(AppState& app) {
    if (!app.showCollection) return;
    const int selectedIndexBeforeDraw = app.selectedIndex;
    ImGui::SetNextWindowSize(ImVec2(900, 600), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Collection");
    if (ImGui::Begin("Collection", &app.showCollection)) {
        SetFocusedPanel(app, "Collection");
        bool collectionFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        if (collectionFocused && !ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showCollection = false;
        }
        if (collectionFocused && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Slash)) {
            app.collectionFocusFilter = true;
        }
        // Layout: watch list left (resizable), details right.
        const float minListW = 180.0f;
        const float minDetailsW = 300.0f;
        ImVec2 collectionAvail = ImGui::GetContentRegionAvail();
        const float maxListW = std::max(minListW, collectionAvail.x - minDetailsW - 6.0f);
        const float listW = std::clamp(app.collectionWatchesWidth, minListW, maxListW);
        const float panelH = collectionAvail.y;

        FocusPaletteSectionChild(app, "Collection/Watches");
        ImGui::BeginChild("##list", ImVec2(listW, panelH), true);
        ImGui::TextUnformatted("Watches");
        ImGui::Checkbox("Show Wishlist", &app.collectionShowWishlist);
        ImGui::SetNextItemWidth(-1.0f);
        bool focusFilter = app.collectionFocusFilter;
        if (focusFilter) {
            ImGui::SetKeyboardFocusHere();
            app.collectionFocusFilter = false;
        }
        ImGui::InputTextWithHint("##collectionfilter", "Filter collection...", app.collectionFilter, sizeof(app.collectionFilter),
            focusFilter ? ImGuiInputTextFlags_AutoSelectAll : ImGuiInputTextFlags_None);

        std::string filter = Trim(app.collectionFilter);
        std::vector<int> order;
        size_t categoryCount = 0;
        for (const Watch& w : app.watches)
            if (w.wishlist == app.collectionShowWishlist) categoryCount++;
        for (int i : SortedWatchIndicesByLabel(app)) {
            if (app.watches[i].wishlist == app.collectionShowWishlist && DbRowMatches(app.watches[i], filter))
                order.push_back(i);
        }
        ImGui::TextDisabled("%zu of %zu %s watches", order.size(), categoryCount,
            app.collectionShowWishlist ? "wishlist" : "collection");
        ImGui::Separator();

        if (categoryCount == 0) {
            ImGui::TextDisabled(app.collectionShowWishlist ? "Wishlist is empty." : "No watches in collection.");
            if (app.watches.empty()) ImGui::TextDisabled("Use Ctrl+/ for commands.");
        } else if (order.empty()) {
            ImGui::TextDisabled("No watches match this filter.");
        }
        if (app.selectedIndex >= 0 &&
            std::find(order.begin(), order.end(), app.selectedIndex) == order.end())
            app.selectedIndex = order.empty() ? -1 : order.front();

        int selPos = -1;
        for (int i = 0; i < (int)order.size(); ++i) if (order[i] == app.selectedIndex) { selPos = i; break; }

        bool listFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_RootAndChildWindows);
        bool textActive = ImGui::GetIO().WantTextInput;
        if (listFocused && !textActive && !order.empty()) {
            if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                selPos = (selPos < 0) ? 0 : std::min(selPos + 1, (int)order.size() - 1);
                app.selectedIndex = order[selPos];
            }
            if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                selPos = (selPos < 0) ? 0 : std::max(selPos - 1, 0);
                app.selectedIndex = order[selPos];
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G) && !ImGui::GetIO().KeyShift) {
                app.selectedIndex = order.front();
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G) && ImGui::GetIO().KeyShift) {
                app.selectedIndex = order.back();
            }
            if (selPos >= 0 && (ImGui::IsKeyPressed(ImGuiKey_E) || ImGui::IsKeyPressed(ImGuiKey_Enter))) {
                OpenEditWatch(app, app.selectedIndex);
            }
            if (selPos >= 0 && (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_X))) {
                app.requestDeleteConfirm = true;
            }
        }

        for (int pos = 0; pos < (int)order.size(); ++pos) {
            int i = order[pos];
            const Watch& w = app.watches[i];
            std::string label = WatchLabel(w) + "##" + w.id;
            if (ImGui::Selectable(label.c_str(), app.selectedIndex == i)) {
                app.selectedIndex = i;
            }
            if (app.selectedIndex == i && (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_K) ||
                ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow) ||
                ImGui::IsKeyPressed(ImGuiKey_G))) {
                ImGui::SetScrollHereY(0.5f);
            }
        }
        ImGui::EndChild();

        // Drag the splitter to resize the Watches column (double-click to reset).
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::InvisibleButton("##collectionresize", ImVec2(6.0f, panelH));
        bool splitHovered = ImGui::IsItemHovered();
        bool splitActive = ImGui::IsItemActive();
        bool splitDeactivated = ImGui::IsItemDeactivated();
        bool splitDoubleClick = splitHovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
        if (splitHovered || splitActive) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (splitActive) {
            app.collectionWatchesWidth = std::clamp(listW + ImGui::GetIO().MouseDelta.x, minListW, maxListW);
        }
        if (splitDoubleClick) {
            app.collectionWatchesWidth = std::clamp(280.0f, minListW, maxListW);
        }
        if (splitDeactivated || splitDoubleClick) SaveCollection(app);

        ImVec2 gripMin = ImGui::GetItemRectMin();
        ImVec2 gripMax = ImGui::GetItemRectMax();
        ImU32 gripCol = ImGui::GetColorU32(splitActive ? ImGuiCol_SeparatorActive : (splitHovered ? ImGuiCol_SeparatorHovered : ImGuiCol_Separator));
        float midX = (gripMin.x + gripMax.x) * 0.5f;
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(midX - 1.0f, gripMin.y), ImVec2(midX + 1.0f, gripMax.y), gripCol);
        if (splitHovered && !splitActive) ImGui::SetTooltip("Drag to resize Watches (double-click to reset)");

        ImGui::SameLine(0.0f, 0.0f);

        // Right panel: details
        FocusPaletteSectionChild(app, "Collection/Details");
        ImGui::BeginChild("##details", ImVec2(0, 0), true);
        if (app.selectedIndex >= 0 && app.selectedIndex < (int)app.watches.size()) {
            Watch& w = app.watches[app.selectedIndex];
            ImGui::Text("%s", w.brand.empty() ? "(No brand)" : w.brand.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("%s", w.model.c_str());
            ImGui::Separator();

            if (ImGui::Button("Edit")) { OpenEditWatch(app, app.selectedIndex); }
            ImGui::SameLine();
            if (ImGui::Button("Delete")) {
                app.requestDeleteConfirm = true;
            }

            if (app.requestDeleteConfirm) {
                ImGui::OpenPopup("Confirm Delete");
                app.requestDeleteConfirm = false;
            }
            if (ImGui::BeginPopupModal("Confirm Delete", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Delete this watch from the collection?\nThis cannot be undone.");
                ImGui::Separator();
                if (ImGui::Button("Delete", ImVec2(120, 0)) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
                    DeleteWatch(app, app.selectedIndex);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(120, 0)) || (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape))) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::Separator();
            if (!w.reference.empty()) { ImGui::Text("Reference:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.reference.c_str()); }
            if (w.paidPrice > 0.0) { ImGui::Text("Paid Price:"); ImGui::SameLine(); ImGui::Text("%.2f", w.paidPrice); }
            if (!w.purchaseDate.empty()) { ImGui::Text("Purchase Date:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.purchaseDate.c_str()); }
            if (w.resalePrice > 0.0) { ImGui::Text("Resale Price:"); ImGui::SameLine(); ImGui::Text("%.2f", w.resalePrice); }
            if (!w.style.empty())     { ImGui::Text("Style:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.style.c_str()); }
            if (!w.movement.empty())  { ImGui::Text("Movement Type:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.movement.c_str()); }
            if (!w.caliber.empty())   { ImGui::Text("Movement Caliber:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.caliber.c_str()); }
            if (!w.caliberId.empty()) {
                Calibre* lc = FindCalibre(app, w.caliberId);
                if (lc) {
                    if (ImGui::SmallButton("View Calibre in Calibre Database")) {
                        ShowCalibreInDatabase(app, lc->id);
                    }
                    if (lc->texture && lc->imageWidth > 0 && lc->imageHeight > 0) {
                        ImGui::SameLine();
                        ImGui::TextDisabled("(image in DB)");
                    }
                }
            }
            if (!w.battery.empty())   { ImGui::Text("Battery:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.battery.c_str()); }
            if (!w.caseSize.empty())  { ImGui::Text("Case Size:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.caseSize.c_str()); }
            if (!w.caseHeight.empty()) { ImGui::Text("Case Height:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.caseHeight.c_str()); }
            if (!w.lugToLug.empty()) { ImGui::Text("Lug to Lug:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.lugToLug.c_str()); }
            if (!w.lugWidth.empty()) { ImGui::Text("Lug Width:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.lugWidth.c_str()); }
            if (!w.crystal.empty()) { ImGui::Text("Crystal:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.crystal.c_str()); }
            if (!w.waterResistance.empty()) { ImGui::Text("Water Resistance:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.waterResistance.c_str()); }
            if (IsBatteryMovementType(w.movement)) {
                if (!w.batteryDate.empty()) { ImGui::Text("Battery Change Date:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.batteryDate.c_str()); }
            } else {
                if (!w.serviceDate.empty()) { ImGui::Text("Last Service Date:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.serviceDate.c_str()); }
            }
            if (!w.notes.empty()) {
                ImGui::Spacing();
                ImGui::Text("Notes:");
                ImGui::TextWrapped("%s", w.notes.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Text("Image");
            if (w.texture && w.imageWidth > 0 && w.imageHeight > 0) {
                // Fit image within available width while preserving aspect
                float availW = ImGui::GetContentRegionAvail().x;
                float maxH = 360.0f;
                float scale = availW / (float)w.imageWidth;
                float dispW = (float)w.imageWidth * scale;
                float dispH = (float)w.imageHeight * scale;
                if (dispH > maxH) {
                    scale = maxH / (float)w.imageHeight;
                    dispW = (float)w.imageWidth * scale;
                    dispH = (float)w.imageHeight * scale;
                }
                ImGui::Image((ImTextureID)(intptr_t)w.texture, ImVec2(dispW, dispH));
                ImGui::TextDisabled("%dx%d  |  %s", w.imageWidth, w.imageHeight, w.imagePath.c_str());
            } else if (!w.imagePath.empty()) {
                ImGui::TextDisabled("Image file missing or failed to load: %s", w.imagePath.c_str());
            } else {
                ImGui::TextDisabled("No image.");
            }
        } else {
            ImGui::TextDisabled("Select a watch from the list.");
        }
        ImGui::EndChild();
    }
    ImGui::End();
    if (app.selectedIndex != selectedIndexBeforeDraw)
        SyncMovementHealthWatchToCollectionSelection(app);
}

static void DbTextCell(AppState& app, const char* id, std::string& field) {
    ImGui::PushID(id);
    ImGui::InputText("##dbcell", &field);
    if (ImGui::IsItemDeactivatedAfterEdit()) SaveCollection(app);
    ImGui::PopID();
}

static void DbPaidPriceCell(AppState& app, Watch& w) {
    ImGui::PushID("paidPrice");
    char buf[32] = {};
    if (w.paidPrice > 0.0) snprintf(buf, sizeof(buf), "%.2f", w.paidPrice);
    ImGui::InputText("##dbprice", buf, sizeof(buf));
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        std::string t = Trim(buf);
        double v = 0.0;
        if (t.empty() || (ParseDouble(t.c_str(), v) && v >= 0.0)) {
            if (w.paidPrice != v) { w.paidPrice = v; SaveCollection(app); }
        } else {
            SetStatus(app, "Enter a valid non-negative paid price.");
        }
    }
    ImGui::PopID();
}

static void DbResalePriceCell(AppState& app, Watch& w) {
    ImGui::PushID("resalePrice");
    char buf[32] = {};
    if (w.resalePrice > 0.0) snprintf(buf, sizeof(buf), "%.2f", w.resalePrice);
    ImGui::InputText("##dbresaleprice", buf, sizeof(buf));
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        std::string t = Trim(buf);
        double v = 0.0;
        if (t.empty() || (ParseDouble(t.c_str(), v) && v >= 0.0)) {
            if (w.resalePrice != v) { w.resalePrice = v; SaveCollection(app); }
        } else {
            SetStatus(app, "Enter a valid non-negative resale price.");
        }
    }
    ImGui::PopID();
}

static void DbMovementCell(AppState& app, Watch& w) {
    ImGui::PushID("movement");
    const char* preview = w.movement.empty() ? "Select..." : w.movement.c_str();
    if (ImGui::BeginCombo("##dbmovement", preview)) {
        if (ImGui::Selectable("(None)", w.movement.empty())) {
            w.movement.clear();
            SaveCollection(app);
        }
        for (int i = 0; i < kMovementTypeCount; ++i) {
            bool isSel = (w.movement == kMovementTypes[i]);
            if (ImGui::Selectable(kMovementTypes[i], isSel)) {
                w.movement = kMovementTypes[i];
                SaveCollection(app);
            }
            if (isSel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::PopID();
}

static void DbCaliberCell(AppState& app, Watch& w) {
    ImGui::PushID("caliber");
    Calibre* linked = FindCalibre(app, w.caliberId);
    ImGui::InputText("##dbcellcal", &w.caliber);
    if (ImGui::IsItemHovered() && linked) {
        ImGui::SetTooltip("Linked to Calibre Database: %s\nEditing text here unlinks and makes it ad-hoc.", linked->name.c_str());
    }
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        Calibre* lc = FindCalibre(app, w.caliberId);
        if (lc && w.caliber != lc->name) w.caliberId.clear();
        SaveCollection(app);
    }
    ImGui::PopID();
}

static bool DbRowMatches(const Watch& w, const std::string& q) {
    if (q.empty()) return true;
    char priceBuf[32] = {};
    char resalePriceBuf[32] = {};
    if (w.paidPrice > 0.0) snprintf(priceBuf, sizeof(priceBuf), "%.2f", w.paidPrice);
    if (w.resalePrice > 0.0) snprintf(resalePriceBuf, sizeof(resalePriceBuf), "%.2f", w.resalePrice);
    std::string hay = w.brand + " " + w.model + " " + w.reference + " " + priceBuf + " " + w.purchaseDate + " " + resalePriceBuf + " " + w.style + " " + w.movement + " " + w.caliber + " " + w.battery
        + " " + w.caseSize + " " + w.caseHeight + " " + w.lugToLug + " " + w.lugWidth + " "
        + w.crystal + " " + w.waterResistance + " " + w.serviceDate + " " + w.batteryDate + " " + w.notes;
    return ContainsCI(hay, q);
}

static void DrawWatchDatabaseWindow(AppState& app) {
    if (!app.showWatchDatabase) return;
    ImGui::SetNextWindowSize(ImVec2(1280, 720), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Watch Database");
    if (ImGui::Begin("Watch Database", &app.showWatchDatabase)) {
        SetFocusedPanel(app, "WatchDatabase");
        bool databaseFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        if (databaseFocused && !ImGui::IsWindowDocked() &&
            ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showWatchDatabase = false;
        }
        if (databaseFocused && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Slash)) {
            app.databaseFocusFilter = true;
        }
        std::string filter = Trim(app.databaseFilter);
        size_t shown = 0;
        size_t categoryCount = 0;
        for (const auto& w : app.watches) {
            if (w.wishlist != app.databaseShowWishlist) continue;
            categoryCount++;
            if (DbRowMatches(w, filter)) shown++;
        }

        ImGui::SetNextItemWidth(280);
        bool focusFilter = app.databaseFocusFilter;
        if (focusFilter) {
            ImGui::SetKeyboardFocusHere();
            app.databaseFocusFilter = false;
        }
        ImGui::InputTextWithHint("##dbfilter", "Filter watches...", app.databaseFilter, sizeof(app.databaseFilter),
            focusFilter ? ImGuiInputTextFlags_AutoSelectAll : ImGuiInputTextFlags_None);
        ImGui::SameLine();
        if (ImGui::Button("Add Watch##db")) OpenAddWatch(app);
        ImGui::SameLine();
        ImGui::Checkbox("Show Wishlist##db", &app.databaseShowWishlist);
        ImGui::SameLine();
        ImGui::TextDisabled("(%zu of %zu %s watches)", shown, categoryCount,
            app.databaseShowWishlist ? "wishlist" : "collection");
        ImGui::Separator();

        FocusPaletteSectionChild(app, "WatchDatabase/Table");
        ImGui::BeginChild("##dbtable", ImVec2(0, 0), true);
        ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX
            | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable
            | ImGuiTableFlags_Hideable | ImGuiTableFlags_SizingFixedFit;
        if (ImGui::BeginTable("##watchdb", 19, flags, ImVec2(0, 0))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Brand", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Model", ImGuiTableColumnFlags_WidthFixed, 140.0f);
            ImGui::TableSetupColumn("Reference", ImGuiTableColumnFlags_WidthFixed, 110.0f);
            ImGui::TableSetupColumn("Paid Price", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("Purchase Date", ImGuiTableColumnFlags_WidthFixed, 125.0f);
            ImGui::TableSetupColumn("Resale Price", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("Style", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Movement Type", ImGuiTableColumnFlags_WidthFixed, 140.0f);
            ImGui::TableSetupColumn("Caliber", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Battery", ImGuiTableColumnFlags_WidthFixed, 100.0f);
            ImGui::TableSetupColumn("Case Size", ImGuiTableColumnFlags_WidthFixed, 90.0f);
            ImGui::TableSetupColumn("Case Height", ImGuiTableColumnFlags_WidthFixed, 95.0f);
            ImGui::TableSetupColumn("Lug to Lug", ImGuiTableColumnFlags_WidthFixed, 95.0f);
            ImGui::TableSetupColumn("Lug Width", ImGuiTableColumnFlags_WidthFixed, 90.0f);
            ImGui::TableSetupColumn("Crystal", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Water Resistance", ImGuiTableColumnFlags_WidthFixed, 130.0f);
            ImGui::TableSetupColumn("Last Service Date", ImGuiTableColumnFlags_WidthFixed, 130.0f);
            ImGui::TableSetupColumn("Battery Change Date", ImGuiTableColumnFlags_WidthFixed, 135.0f);
            ImGui::TableSetupColumn("Notes", ImGuiTableColumnFlags_WidthFixed, 220.0f);
            ImGui::TableHeadersRow();

            for (int i = 0; i < (int)app.watches.size(); ++i) {
                Watch& w = app.watches[i];
                if (w.wishlist != app.databaseShowWishlist || !DbRowMatches(w, filter)) continue;
                ImGui::PushID(i);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                DbTextCell(app, "brand", w.brand);
                ImGui::TableNextColumn();
                DbTextCell(app, "model", w.model);
                ImGui::TableNextColumn();
                DbTextCell(app, "reference", w.reference);
                ImGui::TableNextColumn();
                DbPaidPriceCell(app, w);
                ImGui::TableNextColumn();
                DbTextCell(app, "purchaseDate", w.purchaseDate);
                ImGui::TableNextColumn();
                DbResalePriceCell(app, w);
                ImGui::TableNextColumn();
                DbTextCell(app, "style", w.style);
                ImGui::TableNextColumn();
                DbMovementCell(app, w);
                ImGui::TableNextColumn();
                DbCaliberCell(app, w);
                ImGui::TableNextColumn();
                DbTextCell(app, "battery", w.battery);
                ImGui::TableNextColumn();
                DbTextCell(app, "caseSize", w.caseSize);
                ImGui::TableNextColumn();
                DbTextCell(app, "caseHeight", w.caseHeight);
                ImGui::TableNextColumn();
                DbTextCell(app, "lugToLug", w.lugToLug);
                ImGui::TableNextColumn();
                DbTextCell(app, "lugWidth", w.lugWidth);
                ImGui::TableNextColumn();
                DbTextCell(app, "crystal", w.crystal);
                ImGui::TableNextColumn();
                DbTextCell(app, "waterResistance", w.waterResistance);
                ImGui::TableNextColumn();
                DbTextCell(app, "serviceDate", w.serviceDate);
                ImGui::TableNextColumn();
                DbTextCell(app, "batteryDate", w.batteryDate);
                ImGui::TableNextColumn();
                DbTextCell(app, "notes", w.notes);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

static void DrawThemesWindow(AppState& app) {
    if (!app.showThemes) return;
    ImGui::SetNextWindowSize(ImVec2(680, 720), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Themes");
    if (ImGui::Begin("Themes###themedialog_v2", &app.showThemes)) {
        SetFocusedPanel(app, "Themes");
        int themeCount = ThemeCount();
        app.themeSelection = std::clamp(app.themeSelection, 0, themeCount - 1);
        app.activeTheme = std::clamp(app.activeTheme, 0, themeCount - 1);

        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput) {
            if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                app.themeSelection = (app.themeSelection + 1) % themeCount;
                ApplyTheme(kThemes[app.themeSelection]);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                app.themeSelection = (app.themeSelection - 1 + themeCount) % themeCount;
                ApplyTheme(kThemes[app.themeSelection]);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G)) {
                app.themeSelection = ImGui::GetIO().KeyShift ? themeCount - 1 : 0;
                ApplyTheme(kThemes[app.themeSelection]);
            }
        }
        bool suppressEnter = app.themesIgnoreEnterFrames > 0;
        if (app.themesIgnoreEnterFrames > 0) app.themesIgnoreEnterFrames--;
        bool confirm = false, cancel = false;
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
            if (!suppressEnter && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) confirm = true;
            if (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) cancel = true;
        }

        ImGui::Text("Themes (live preview)");
        ImGui::SameLine();
        ImGui::TextDisabled("(%d themes)", themeCount);
        ImGui::TextDisabled("Swatches: Background, Frame, Accent, Text");
        ImGui::Separator();

        FocusPaletteSectionChild(app, "Themes/List");
        ImGui::BeginChild("##themelist", ImVec2(0, 185), true);
        bool navPressed = ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_K)
            || ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)
            || ImGui::IsKeyPressed(ImGuiKey_G);
        for (int i = 0; i < themeCount; ++i) {
            const ThemeDef& t = kThemes[i];
            std::string label = t.name + (t.light ? "  [light]" : "  [dark]");
            if (i == app.activeTheme) label += "  (active)";
            label += "##theme" + std::to_string(i);
            if (ImGui::Selectable(label.c_str(), i == app.themeSelection)) {
                app.themeSelection = i;
                ApplyTheme(t);
            }
            if (i == app.themeSelection && (ImGui::IsWindowAppearing() || navPressed))
                ImGui::SetScrollHereY(0.5f);
            ImVec2 rmin = ImGui::GetItemRectMin(), rmax = ImGui::GetItemRectMax();
            float sw = 14.0f, gap = 3.0f, total = sw * 4 + gap * 3;
            float x = rmax.x - total - 8.0f;
            float y = rmin.y + 2.0f, h = (rmax.y - rmin.y) - 4.0f;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec4 cols[4] = { t.bg, t.frame, t.accent, t.text };
            for (int k = 0; k < 4; ++k) {
                ImVec2 a(x + k * (sw + gap), y);
                ImVec2 b(a.x + sw, y + h);
                dl->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(cols[k]));
                dl->AddRect(a, b, IM_COL32(140, 140, 140, 255));
            }
        }
        ImGui::EndChild();

        ThemeDef& selectedTheme = kThemes[app.themeSelection];
        bool themeChanged = ImGui::InputText("Name", &selectedTheme.name);
        if (ImGui::IsItemDeactivatedAfterEdit() && Trim(selectedTheme.name).empty()) {
            selectedTheme.name = "Untitled Theme";
            themeChanged = true;
        }
        themeChanged |= ImGui::Checkbox("Light palette", &selectedTheme.light);
        themeChanged |= ImGui::ColorEdit4("Background", &selectedTheme.bg.x);
        themeChanged |= ImGui::ColorEdit4("Child panels", &selectedTheme.child.x);
        themeChanged |= ImGui::ColorEdit4("Input frames", &selectedTheme.frame.x);
        themeChanged |= ImGui::ColorEdit4("Accent", &selectedTheme.accent.x);
        themeChanged |= ImGui::ColorEdit4("Text", &selectedTheme.text.x);
        themeChanged |= ImGui::ColorEdit4("Borders", &selectedTheme.border.x);
        themeChanged |= ImGui::SliderFloat("Rounding", &selectedTheme.rounding, 0.0f, 12.0f, "%.1f px");
        if (themeChanged && !Trim(selectedTheme.name).empty()) {
            ApplyTheme(selectedTheme);
            SaveThemes(app);
        }

        ImGui::BeginDisabled(themeCount >= 256);
        if (ImGui::Button("Add Theme")) {
            ThemeDef added = selectedTheme;
            std::string baseName = "Custom Theme";
            added.name = baseName;
            int suffix = 2;
            auto nameExists = [&](const std::string& name) {
                for (const ThemeDef& existing : kThemes)
                    if (ToLower(existing.name) == ToLower(name)) return true;
                return false;
            };
            while (nameExists(added.name)) added.name = baseName + " " + std::to_string(suffix++);
            kThemes.push_back(added);
            app.themeSelection = ThemeCount() - 1;
            app.themesIgnoreEnterFrames = 1;
            ApplyTheme(kThemes[app.themeSelection]);
            SaveThemes(app);
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(themeCount <= 1);
        if (ImGui::Button("Remove Theme")) ImGui::OpenPopup("Confirm Remove Theme");
        ImGui::EndDisabled();
        if (ImGui::BeginPopupModal("Confirm Remove Theme", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Remove theme \"%s\"?", kThemes[app.themeSelection].name.c_str());
            ImGui::Separator();
            if (ImGui::Button("Remove", ImVec2(120, 0))) {
                int removed = app.themeSelection;
                kThemes.erase(kThemes.begin() + removed);
                if (app.activeTheme > removed) --app.activeTheme;
                else if (app.activeTheme == removed) app.activeTheme = std::min(removed, ThemeCount() - 1);
                if (app.themeBeforeDialog > removed) --app.themeBeforeDialog;
                else if (app.themeBeforeDialog == removed) app.themeBeforeDialog = app.activeTheme;
                app.themeSelection = std::min(removed, ThemeCount() - 1);
                ApplyTheme(kThemes[app.themeSelection]);
                SaveThemes(app);
                SaveCollection(app);
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Keep Theme", ImVec2(120, 0))) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::Separator();
        if (ImGui::Button("Apply")) confirm = true;
        ImGui::SameLine();
        if (ImGui::Button("Cancel##themes")) cancel = true;
        ImGui::SameLine();
        ImGui::TextDisabled("j/k navigate, g/G jump, Enter apply, Esc cancel");

        if (confirm) {
            app.activeTheme = app.themeSelection;
            SaveCollection(app);
            SetStatus(app, "Theme: " + kThemes[app.activeTheme].name);
            app.showThemes = false;
        } else if (cancel) {
            app.themeBeforeDialog = std::clamp(app.themeBeforeDialog, 0, ThemeCount() - 1);
            ApplyTheme(kThemes[app.themeBeforeDialog]);
            app.showThemes = false;
        }
    }
    ImGui::End();
}

static void DrawMarketPriceForm(AppState& app) {
    if (!app.showMarketPriceForm) return;
    ImGui::SetNextWindowSize(ImVec2(500, 340), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Market Price Entry");
    const char* title = app.editingPriceEntry ? "Edit Price Entry###MarketPrice" : "Add Price Entry###MarketPrice";
    if (ImGui::Begin(title, &app.showMarketPriceForm)) {
        SetFocusedPanel(app, "MarketPriceForm");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)) {
            if (!ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                app.showMarketPriceForm = false;
                ClearPriceForm(app);
            }
            if (ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)))
                SubmitPriceForm(app);
        }

        if (app.watches.empty()) {
            ImGui::TextDisabled("No watches in collection.");
        } else {
            int formWidx = -1;
            for (int i = 0; i < (int)app.watches.size(); ++i)
                if (app.watches[i].id == app.marketFormWatchId) { formWidx = i; break; }
            if (formWidx < 0) { formWidx = 0; app.marketFormWatchId = app.watches[0].id; }

            if (ImGui::Button("<##pricePrevWatch")) {
                formWidx = (formWidx - 1 + (int)app.watches.size()) % (int)app.watches.size();
                app.marketFormWatchId = app.watches[formWidx].id;
            }
            ImGui::SameLine();
            if (ImGui::BeginCombo("Watch", WatchLabel(app.watches[formWidx]).c_str())) {
                for (int i = 0; i < (int)app.watches.size(); ++i) {
                    bool isSel = (i == formWidx);
                    if (ImGui::Selectable(WatchLabel(app.watches[i]).c_str(), isSel)) {
                        formWidx = i;
                        app.marketFormWatchId = app.watches[i].id;
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            if (ImGui::Button(">##priceNextWatch")) {
                formWidx = (formWidx + 1) % (int)app.watches.size();
                app.marketFormWatchId = app.watches[formWidx].id;
            }
        }

        ImGui::Separator();
        ImGui::InputText("Date", app.fPriceDate, sizeof(app.fPriceDate));
        ImGui::SameLine();
        ImGui::TextDisabled("(YYYY-MM-DD)");
        ImGui::InputText("Price", app.fPriceValue, sizeof(app.fPriceValue));
        ImGui::InputText("Source", app.fPriceSource, sizeof(app.fPriceSource));
        ImGui::SameLine();
        ImGui::TextDisabled("(eBay, Chrono24, AD, etc.)");
        ImGui::Separator();
        if (ImGui::Button(app.editingPriceEntry ? "Save Price" : "Add Price")) {
            SubmitPriceForm(app);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel##price")) {
            app.showMarketPriceForm = false;
            ClearPriceForm(app);
        }
    }
    ImGui::End();
}

static void DrawMarketTrendsWindow(AppState& app) {
    if (!app.showMarketTrends) return;
    EnsureMarketWatch(app);

    std::time_t now = std::time(nullptr);
    std::tm* nowTm = std::localtime(&now);
    int currentYear = nowTm->tm_year + 1900;
    if (app.marketYearFrom == 0) app.marketYearFrom = currentYear;
    if (app.marketYearTo == 0) app.marketYearTo = currentYear;
    if (app.marketYearFrom < 2000) app.marketYearFrom = 2000;
    if (app.marketYearTo < 2000) app.marketYearTo = 2000;
    if (app.marketYearFrom > currentYear + 1) app.marketYearFrom = currentYear + 1;
    if (app.marketYearTo > currentYear + 1) app.marketYearTo = currentYear + 1;
    if (app.marketYearFrom > app.marketYearTo) app.marketYearFrom = app.marketYearTo;

    ImGui::SetNextWindowSize(ImVec2(1100, 720), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Market Trends");
    if (ImGui::Begin("Market Trends", &app.showMarketTrends)) {
        SetFocusedPanel(app, "MarketTrends");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() &&
            ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showMarketTrends = false;
        }

        if (app.watches.empty()) {
            ImGui::TextDisabled("No watches in collection yet.");
        } else {
            int widx = MarketWatchIndex(app);
            if (widx < 0) { EnsureMarketWatch(app); widx = MarketWatchIndex(app); }

            if (ImGui::Button("<##mktPrevWatch")) ShiftMarketWatch(app, -1);
            ImGui::SameLine();
            ImGui::Text("Watch: %s", WatchLabel(app.watches[widx]).c_str());
            ImGui::SameLine();
            if (ImGui::Button(">##mktNextWatch")) ShiftMarketWatch(app, 1);
            ImGui::SameLine();
            if (ImGui::Button("Add Price")) OpenAddPriceForm(app, app.marketWatchId);

            ImGui::SameLine();
            ImGui::Dummy(ImVec2(20, 0));
            ImGui::SameLine();
            ImGui::TextUnformatted("Range:");
            ImGui::SameLine();
            if (ImGui::Button("-##yfrom")) app.marketYearFrom--;
            ImGui::SameLine();
            ImGui::Text("%d", app.marketYearFrom);
            ImGui::SameLine();
            if (ImGui::Button("+##yfrom")) app.marketYearFrom++;
            ImGui::SameLine();
            ImGui::TextUnformatted("to");
            ImGui::SameLine();
            if (ImGui::Button("-##yto")) app.marketYearTo--;
            ImGui::SameLine();
            ImGui::Text("%d", app.marketYearTo);
            ImGui::SameLine();
            if (ImGui::Button("+##yto")) app.marketYearTo++;
            ImGui::SameLine();
            if (ImGui::Button("This Year")) { app.marketYearFrom = currentYear; app.marketYearTo = currentYear; }
            if (app.marketYearFrom > app.marketYearTo) app.marketYearFrom = app.marketYearTo;

            ImGui::TextDisabled("Log retail/market prices per date (eBay, Chrono24, AD, etc.) to see trends.");
            ImGui::Separator();

            std::vector<int> orderAll = SortedPriceIndices(app, app.marketWatchId);
            std::vector<int> order;
            std::string fromKey = std::to_string(app.marketYearFrom) + "-01-01";
            std::string toKey = std::to_string(app.marketYearTo) + "-12-31";
            for (int i : orderAll) {
                const auto& p = app.priceEntries[i];
                if (p.date >= fromKey && p.date <= toKey) order.push_back(i);
            }

            std::vector<GraphPoint> pts;
            for (int i : order) {
                const PriceEntry& p = app.priceEntries[i];
                pts.push_back({DateToDayNumber(p.date), p.price, p.date});
            }
            double xlo = DateToDayNumber(DateKey(app.marketYearFrom, 1, 1));
            double xhi = DateToDayNumber(DateKey(app.marketYearTo, 12, 31));
            if (xhi - xlo < 1e-9) { xlo -= 1.0; xhi += 1.0; }
            if (pts.size() == 1) {
                // keep range but ensure point is visible; DrawLineGraph handles mapping
            }

            FocusPaletteSectionChild(app, "MarketTrends/Graph");
            ImGui::BeginChild("##marketgraph", ImVec2(-360, 0), true);
            ImGui::Text("Price Trend (%d - %d)", app.marketYearFrom, app.marketYearTo);
            ImGui::Separator();
            DrawLineGraph("Price", "", pts, xlo, xhi, false, true);

            // quick stats
            if (!order.empty()) {
                double minP = app.priceEntries[order[0]].price;
                double maxP = minP, sum = 0.0;
                for (int i : order) { minP = std::min(minP, app.priceEntries[i].price); maxP = std::max(maxP, app.priceEntries[i].price); sum += app.priceEntries[i].price; }
                double avg = sum / (double)order.size();
                const PriceEntry& latest = app.priceEntries[order.back()];
                ImGui::Separator();
                ImGui::Text("Latest: %.2f  (%s, %s)", latest.price, latest.date.c_str(), latest.source.empty() ? "no source" : latest.source.c_str());
                ImGui::Text("Min: %.2f   Max: %.2f   Avg: %.2f   Points: %zu", minP, maxP, avg, order.size());
            } else {
                ImGui::TextDisabled("No price entries in selected range.");
            }
            ImGui::EndChild();

            ImGui::SameLine();
            FocusPaletteSectionChild(app, "MarketTrends/Entries");
            ImGui::BeginChild("##marketlist", ImVec2(0, 0), true);
            ImGui::Text("Price Entries (%zu)", order.size());
            ImGui::Separator();
            bool listFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput;
            if (listFocused) {
                if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) ShiftMarketPriceSelection(app, 1);
                if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) ShiftMarketPriceSelection(app, -1);
                if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_E)) OpenEditPriceForm(app, app.marketSelectedPriceId);
                if (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_X)) DeletePriceEntry(app, app.marketSelectedPriceId);
            }
            if (order.empty()) {
                ImGui::TextDisabled("No price entries for this range.");
                ImGui::TextDisabled("Use 'Add Price' to log one.");
            }
            for (int i : order) {
                const PriceEntry& p = app.priceEntries[i];
                bool selected = (app.marketSelectedPriceId == p.id);
                char buf[256];
                const char* src = p.source.empty() ? "-" : p.source.c_str();
                snprintf(buf, sizeof(buf), "%s  %.2f  [%s]##mkt%s", p.date.c_str(), p.price, src, p.id.c_str());
                if (ImGui::Selectable(buf, selected)) app.marketSelectedPriceId = p.id;
                if (selected && (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_K) ||
                                 ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)))
                    ImGui::SetScrollHereY(0.5f);
            }
            ImGui::Separator();
            if (ImGui::Button("Edit##mkt")) OpenEditPriceForm(app, app.marketSelectedPriceId);
            ImGui::SameLine();
            if (ImGui::Button("Delete##mkt")) DeletePriceEntry(app, app.marketSelectedPriceId);
            ImGui::EndChild();
        }
    }
    ImGui::End();
    DrawMarketPriceForm(app);
}

static void CmdJumpCollection(AppState& app) { app.showCollection = true; RequestFocus(app, "Collection"); }
static void CmdJumpAddWatch(AppState& app) { if (app.showAddWatch) RequestFocus(app, "AddWatch"); else { OpenAddWatch(app); } }
static void CmdJumpJournal(AppState& app) { if (app.showJournal) RequestFocus(app, "Journal"); else CmdShowJournal(app); }
static void CmdJumpWatchDatabase(AppState& app) { app.showWatchDatabase = true; RequestFocus(app, "Watch Database"); }
static void CmdJumpCalibreDatabase(AppState& app) { app.showCalibreDatabase = true; RequestFocus(app, "Calibre Database"); }
static void CmdJumpCalibreForm(AppState& app) {
    if (app.showCalibreForm) RequestFocus(app, "CalibreForm");
    else CmdAddCalibre(app);
}
static void CmdJumpCollectionTrends(AppState& app) { app.showCollectionTrends = true; RequestFocus(app, "Collection Trends"); }
static void CmdJumpCollectionValue(AppState& app) { app.showCollectionValue = true; RequestFocus(app, "Watch Collection Value"); }
static void CmdJumpMarketTrends(AppState& app) { EnsureMarketWatch(app); app.showMarketTrends = true; RequestFocus(app, "Market Trends"); }
static void CmdJumpMovementHealth(AppState& app) { EnsureMovementWatch(app); app.showMovementHealth = true; RequestFocus(app, "Movement Health"); }
static void CmdJumpThemes(AppState& app) { if (app.showThemes) RequestFocus(app, "Themes"); else CmdShowThemes(app); }
static void CmdJumpKeybindings(AppState& app) { app.showKeybindings = true; RequestFocus(app, "Keybindings"); }
static void CmdJumpTimeSetter(AppState& app) { app.showTimeSetter = true; RequestFocus(app, "Time Setter Clock"); }

static bool FocusedPanelIsOpen(const AppState& app) {
    const std::string& panel = app.focusedPanel;
    if (panel == "Collection") return app.showCollection;
    if (panel == "AddWatch") return app.showAddWatch;
    if (panel == "Journal") return app.showJournal;
    if (panel == "WatchDatabase") return app.showWatchDatabase;
    if (panel == "CalibreDatabase") return app.showCalibreDatabase;
    if (panel == "CalibreForm") return app.showCalibreForm;
    if (panel == "CollectionTrends") return app.showCollectionTrends;
    if (panel == "CollectionValue") return app.showCollectionValue;
    if (panel == "MarketTrends") return app.showMarketTrends;
    if (panel == "MarketPriceForm") return app.showMarketPriceForm;
    if (panel == "MovementHealth") return app.showMovementHealth;
    if (panel == "MovementReadingForm") return app.showMovementReadingForm;
    if (panel == "Themes") return app.showThemes;
    if (panel == "Keybindings") return app.showKeybindings;
    if (panel == "TimeSetter") return app.showTimeSetter;
    if (panel == "FileDialog") return app.showFileDialog;
    return false;
}

static bool CommandVisibleForFocus(const AppState& app, const CommandItem& c) {
    const std::string& f = app.focusedPanel;
    if (c.scope == CommandScope::Global) return true;
    if (!FocusedPanelIsOpen(app)) return false;
    if (c.scope == CommandScope::Collection) return f == "Collection";
    if (c.scope == CommandScope::AddWatch) return f == "AddWatch";
    if (c.scope == CommandScope::Journal) return f == "Journal";
    if (c.scope == CommandScope::WatchDatabase) return f == "WatchDatabase";
    if (c.scope == CommandScope::CalibreDatabase) return f == "CalibreDatabase";
    if (c.scope == CommandScope::CalibreForm) return f == "CalibreForm";
    if (c.scope == CommandScope::CollectionTrends) return f == "CollectionTrends";
    if (c.scope == CommandScope::CollectionValue) return f == "CollectionValue";
    if (c.scope == CommandScope::MarketTrends) return f == "MarketTrends" || f == "MarketPriceForm";
    if (c.scope == CommandScope::MovementHealth) return f == "MovementHealth" || f == "MovementReadingForm";
    if (c.scope == CommandScope::Themes) return f == "Themes";
    if (c.scope == CommandScope::Keybindings) return f == "Keybindings";
    if (c.scope == CommandScope::FileDialog) return f == "FileDialog";
    return false;
}

static void DrawCommandPalette(AppState& app, bool& requestQuit) {
    if (!app.showCommandPalette) {
        ClosePopupByNameIfOpen("Command Palette");
        return;
    }

    ImGui::OpenPopup("Command Palette");
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.35f));
    ImGui::SetNextWindowSize(ImVec2(560, 0));

    if (ImGui::BeginPopupModal("Command Palette", &app.showCommandPalette, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            app.showCommandPalette = false;
            app.commandResultsSelected = false;
            app.commandResultsFocusPending = false;
            ImGui::CloseCurrentPopup();
        }
        bool submitted = ImGui::InputText("##cmd", app.commandQuery, sizeof(app.commandQuery),
            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        bool queryChanged = ImGui::IsItemEdited();
        bool queryClicked = ImGui::IsItemClicked();
        if (queryChanged || queryClicked) {
            app.commandSelection = 0;
            app.commandResultsSelected = false;
            app.commandResultsFocusPending = false;
        }
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

        struct PaletteEntry {
            std::string group;
            CommandItem command;
            bool requestsQuit = false;
        };
        std::vector<PaletteEntry> commands;
        auto addCommand = [&](const std::string& group, const CommandItem& command, bool requestsQuit = false) {
            commands.push_back({ group, command, requestsQuit });
        };

        for (const std::string& id : gCommandPaletteConfig.windows) {
            for (const WindowCommandDef& window : kWindowCommands) {
                if (id == window.id) {
                    addCommand("Windows to open or focus", { window.name, window.hint, window.action, CommandScope::Global, {}, {} });
                    break;
                }
            }
        }
        if (FocusedPanelIsOpen(app)) {
            auto sectionIds = gCommandPaletteConfig.sections.find(app.focusedPanel);
            if (sectionIds != gCommandPaletteConfig.sections.end()) {
                for (const std::string& id : sectionIds->second) {
                    for (const SectionCommandDef& section : kSectionCommands) {
                        if (id == section.id) {
                            addCommand("Sections in " + app.focusedPanel,
                                { section.name, section.hint, CmdFocusPaletteSection, CommandScope::Global, section.target, {} });
                            break;
                        }
                    }
                }
            }

            std::string actionPanel = app.focusedPanel;
            auto actionIds = gCommandPaletteConfig.actions.find(actionPanel);
            if (actionIds == gCommandPaletteConfig.actions.end()) {
                if (actionPanel == "MarketPriceForm") actionPanel = "MarketTrends";
                else if (actionPanel == "MovementReadingForm") actionPanel = "MovementHealth";
                actionIds = gCommandPaletteConfig.actions.find(actionPanel);
            }
            if (actionIds != gCommandPaletteConfig.actions.end()) {
                for (const std::string& id : actionIds->second) {
                    for (int i = 0; i < kCommandCount; ++i) {
                        const CommandItem& command = kCommands[i];
                        if (id == command.id && CommandVisibleForFocus(app, command)) {
                            addCommand("Actions in " + app.focusedPanel, command);
                            break;
                        }
                    }
                }
            }
        }
        for (const std::string& id : gCommandPaletteConfig.globalActions) {
            if (id == "palette.quit") {
                addCommand("Global actions", { "Quit", "Exit the application", nullptr, CommandScope::Global, {}, id }, true);
                continue;
            }
            for (int i = 0; i < kCommandCount; ++i) {
                const CommandItem& command = kCommands[i];
                if (id == command.id) {
                    addCommand("Global actions", command);
                    break;
                }
            }
        }

        std::vector<int> matches;
        for (int i = 0; i < (int)commands.size(); ++i) {
            const CommandItem& command = commands[i].command;
            if (ContainsCI(command.name, app.commandQuery) || ContainsCI(command.hint, app.commandQuery))
                matches.push_back(i);
        }
        if (app.commandSelection >= (int)matches.size() || app.commandSelection < 0) app.commandSelection = 0;

        bool navigateDown = ImGui::IsKeyPressed(ImGuiKey_DownArrow)
            || (ImGui::IsKeyPressed(ImGuiKey_N) && ImGui::GetIO().KeyCtrl)
            || (ImGui::IsKeyPressed(ImGuiKey_J) && !ImGui::GetIO().WantTextInput);
        bool navigateUp = ImGui::IsKeyPressed(ImGuiKey_UpArrow)
            || (ImGui::IsKeyPressed(ImGuiKey_P) && ImGui::GetIO().KeyCtrl)
            || (ImGui::IsKeyPressed(ImGuiKey_K) && !ImGui::GetIO().WantTextInput);
        int total = (int)matches.size();
        if (total > 0) {
            if (navigateDown) {
                if (!app.commandResultsSelected) {
                    app.commandSelection = 0;
                    app.commandResultsSelected = true;
                    app.commandResultsFocusPending = true;
                } else {
                    app.commandSelection++;
                }
            }
            if (navigateUp) {
                if (!app.commandResultsSelected) {
                    app.commandSelection = total - 1;
                    app.commandResultsSelected = true;
                    app.commandResultsFocusPending = true;
                } else {
                    app.commandSelection--;
                }
            }
            if (app.commandSelection < 0) app.commandSelection = total - 1;
            if (app.commandSelection >= total) app.commandSelection = 0;
        } else {
            app.commandResultsSelected = false;
            app.commandResultsFocusPending = false;
            app.commandSelection = 0;
        }

        ImGui::Separator();
        ImGui::BeginChild("##cmdlist", ImVec2(0, 260), false);
        int idxShown = 0;
        bool commandExecuted = false;
        std::string previousGroup;
        for (int mi = 0; mi < (int)matches.size(); ++mi) {
            int ci = matches[mi];
            const PaletteEntry& entry = commands[ci];
            const CommandItem& command = entry.command;
            if (entry.group != previousGroup) {
                if (!previousGroup.empty()) ImGui::Spacing();
                ImGui::TextDisabled("%s", entry.group.c_str());
                previousGroup = entry.group;
            }
            bool selected = app.commandResultsSelected && idxShown == app.commandSelection;
            std::string label = command.name + "##cmd" + std::to_string(ci);
            if (ImGui::Selectable(label.c_str(), selected)) {
                commandExecuted = true;
                app.commandSelection = idxShown;
                app.commandResultsSelected = true;
                app.commandResultsFocusPending = false;
                app.palettePayload = command.payload;
                if (entry.requestsQuit) requestQuit = true;
                else if (command.action) command.action(app);
                app.showCommandPalette = false;
                app.commandQuery[0] = '\0';
                app.commandSelection = 0;
                app.commandResultsSelected = false;
                ImGui::CloseCurrentPopup();
            }
            if (selected) ImGui::SetItemDefaultFocus();
            if (app.commandResultsFocusPending && selected) {
                ImGui::SetFocusID(GImGui->LastItemData.ID, GImGui->CurrentWindow);
                app.commandResultsFocusPending = false;
            }
            ImGui::SameLine(300);
            ImGui::TextDisabled("%s", command.hint.c_str());
            idxShown++;
        }
        if (idxShown == 0) {
            ImGui::TextDisabled("No matching commands.");
        }
        ImGui::EndChild();

        if (submitted && total > 0 && !commandExecuted) {
            if (app.commandSelection < (int)matches.size()) {
                int ci = matches[app.commandSelection];
                const PaletteEntry& entry = commands[ci];
                app.palettePayload = entry.command.payload;
                if (entry.requestsQuit) requestQuit = true;
                else if (entry.command.action) entry.command.action(app);
            }
            app.showCommandPalette = false;
            app.commandQuery[0] = '\0';
            app.commandSelection = 0;
            app.commandResultsSelected = false;
            app.commandResultsFocusPending = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::TextDisabled("Down focuses the first result; Up/Down navigate, Enter runs, Esc closes. Context: %s", app.focusedPanel.empty() ? "none" : app.focusedPanel.c_str());
        ImGui::EndPopup();
    } else {
        app.commandQuery[0] = '\0';
        app.commandSelection = 0;
        app.commandResultsSelected = false;
        app.commandResultsFocusPending = false;
    }
}

static void DrawKeybindingsWindow(AppState& app) {
    if (!app.showKeybindings) return;
    ImGui::SetNextWindowSize(ImVec2(520, 360), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Keybindings");
    if (ImGui::Begin("Keybindings", &app.showKeybindings)) {
        SetFocusedPanel(app, "Keybindings");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            app.showKeybindings = false;
        }
        ImGui::TextUnformatted("Global");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open command palette (everything is available here)");
        ImGui::BulletText("?       : Show this keybindings help");
        ImGui::BulletText("Ctrl+S  : Save collection");
        ImGui::BulletText("Esc     : Close focused window / dialog");
        ImGui::BulletText("Tab     : Move between fields and buttons");
        ImGui::Spacing();

        ImGui::TextUnformatted("Command Palette");
        ImGui::Separator();
        ImGui::BulletText("Type          : Filter commands");
        ImGui::BulletText("Up/Down, Ctrl+P/N, j/k : Navigate");
        ImGui::BulletText("Enter         : Run selected command");
        ImGui::BulletText("Esc           : Close palette");
        ImGui::Spacing();

        ImGui::TextUnformatted("Collection List");
        ImGui::Separator();
        ImGui::BulletText("j / Down : Select next watch");
        ImGui::BulletText("k / Up   : Select previous watch");
        ImGui::BulletText("g / G    : Jump to first / last");
        ImGui::BulletText("e / Enter: Edit selected watch");
        ImGui::BulletText("x / Del  : Delete selected watch (confirm)");
        ImGui::Spacing();

        ImGui::TextUnformatted("Add / Edit Watch");
        ImGui::Separator();
        ImGui::BulletText("Tab           : Next field");
        ImGui::BulletText("Ctrl+B        : Browse for image");
        ImGui::BulletText("Ctrl+K        : Pick caliber from Calibre Database (or click From DB...)");
        ImGui::BulletText("              : Typing manually uses ad-hoc caliber text");
        ImGui::BulletText("Ctrl+Enter    : Save watch");
        ImGui::BulletText("Esc           : Cancel");
        ImGui::Spacing();

        ImGui::TextUnformatted("Calibre Database");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open via 'Show Calibre Database' or 'Add Calibre'");
        ImGui::BulletText("j/k, Up/Down : Select previous / next calibre");
        ImGui::BulletText("g / G        : Jump to first / last calibre");
        ImGui::BulletText("/            : Focus the filter box");
        ImGui::BulletText("n            : Add a new calibre");
        ImGui::BulletText("e / Enter    : Edit selected calibre");
        ImGui::BulletText("x / Del      : Delete selected calibre (confirm)");
        ImGui::BulletText("Esc          : Close window");
        ImGui::BulletText("Ctrl+K (in picker/form contexts): Calibre picker in watch form");
        ImGui::BulletText("Ctrl+Enter   : Save calibre form");
        ImGui::BulletText("Ctrl+B       : Browse image in calibre form");
        ImGui::Spacing();

        ImGui::TextUnformatted("Calibre Picker (watch form)");
        ImGui::Separator();
        ImGui::BulletText("Type            : Filter calibres");
        ImGui::BulletText("Up/Down, Ctrl+P/N: Navigate matches");
        ImGui::BulletText("Enter / double-click : Select calibre and link it to the watch");
        ImGui::BulletText("Esc             : Close picker");
        ImGui::Spacing();

        ImGui::TextUnformatted("Journal");
        ImGui::Separator();
        ImGui::BulletText("h/l or Left/Right : Previous / next day");
        ImGui::BulletText("j/k or Down/Up    : Previous / next week");
        ImGui::BulletText("g / G        : First / last day of month");
        ImGui::BulletText("[ / ]        : Previous / next month");
        ImGui::BulletText("t            : Jump to today");
        ImGui::BulletText("Enter        : Focus worn watches list");
        ImGui::BulletText("/            : Filter worn watches (Up/Down select, Enter list)");
        ImGui::BulletText("j/k, Space   : Navigate / toggle worn watch");
        ImGui::BulletText("Wishlist watches are excluded from the worn-watch list");
        ImGui::BulletText("n            : Focus notes");
        ImGui::Spacing();

        ImGui::TextUnformatted("Collection Trends");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open via 'Show Collection Trends'");
        ImGui::BulletText("View    : Switch between Most Worn, Case Size, and Style trends");
        ImGui::BulletText("Style   : Filter all trend views to a single watch style");
        ImGui::BulletText("Year    : +/- or 'This Year' to change the trend year");
        ImGui::BulletText("Click a bar/point to select that watch in the collection");
        ImGui::BulletText("Esc     : Close window");
        ImGui::Spacing();

        ImGui::TextUnformatted("Watch Collection Value");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open via 'Show Collection Value'");
        ImGui::BulletText("Filter by text, brand, style, movement type, or only paid-priced watches");
        ImGui::BulletText("Compare paid and resale totals; sort by either price; click a watch or bar to select/filter");
        ImGui::BulletText("Set Paid Price and Resale Price in the Add/Edit Watch form or Watch Database");
        ImGui::BulletText("Wishlist watches are excluded from collection value totals and rows");
        ImGui::BulletText("Esc     : Close window");
        ImGui::Spacing();

        ImGui::TextUnformatted("Market Trends");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open via 'Show Market Trends'");
        ImGui::BulletText("Track retail/market price by date and source (eBay, Chrono24, etc.)");
        ImGui::BulletText("Range   : Set From/To year (defaults to current year), or 'This Year'");
        ImGui::BulletText("j/k, Up/Down : Select previous / next price entry");
        ImGui::BulletText("Enter / e    : Edit selected price entry");
        ImGui::BulletText("x / Del      : Delete selected price entry");
        ImGui::BulletText("Ctrl+Enter   : Save price form");
        ImGui::BulletText("Esc          : Close price form / window");
        ImGui::Spacing();

        ImGui::TextUnformatted("Themes");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open via 'Themes'");
        ImGui::BulletText("j/k, Up/Down : Preview next / previous theme");
        ImGui::BulletText("g / G        : Jump to first / last theme");
        ImGui::BulletText("Enter        : Apply the previewed theme");
        ImGui::BulletText("Esc          : Cancel and restore previous theme");
        ImGui::Spacing();

        ImGui::TextUnformatted("Watch Database");
        ImGui::Separator();
        ImGui::BulletText("Ctrl+/  : Open via 'Show Watch Database'");
        ImGui::BulletText("Show Wishlist : Toggle between owned and wanted watches");
        ImGui::BulletText("Tab     : Move between editable table cells");
        ImGui::BulletText("Enter   : Finish editing a cell (saves automatically)");
        ImGui::BulletText("Esc     : Close window");
        ImGui::Spacing();

        ImGui::TextUnformatted("Movement Health");
        ImGui::Separator();
        ImGui::BulletText("Tracks mechanical, automatic, and solar watches only");
        ImGui::BulletText("Ctrl+/  : Everything is available in the command palette");
        ImGui::BulletText("        (open, choose watch, add/edit/delete reading, submit)");
        ImGui::BulletText("j/k, Up/Down : Select previous / next reading");
        ImGui::BulletText("Enter / e    : Edit selected reading");
        ImGui::BulletText("x / Del      : Delete selected reading");
        ImGui::BulletText("Ctrl+Enter   : Save reading form");
        ImGui::BulletText("Esc          : Close reading form / window");
        ImGui::Spacing();

        ImGui::TextUnformatted("File Picker (image browse)");
        ImGui::Separator();
        ImGui::BulletText("j / Down : Next item");
        ImGui::BulletText("k / Up   : Previous item");
        ImGui::BulletText("h / Left : Parent directory");
        ImGui::BulletText("l / Right: Open directory / select file");
        ImGui::BulletText("Enter    : Open directory / choose image");
        ImGui::BulletText("g / G    : Jump to top / bottom");
        ImGui::BulletText("a        : Toggle show all files");
        ImGui::BulletText("Ctrl+L   : Focus path field");
        ImGui::BulletText("Esc      : Cancel");
    }
    ImGui::End();
}

static void ToggleJournalWatch(AppState& app, JournalEntry& entry, const std::string& id) {
    auto it = std::find(entry.watchIds.begin(), entry.watchIds.end(), id);
    if (it != entry.watchIds.end()) entry.watchIds.erase(it);
    else entry.watchIds.push_back(id);
    SaveCollection(app);
}

static void DrawJournalWindow(AppState& app) {
    if (!app.showJournal) return;
    EnsureJournalDate(app);
    ImGui::SetNextWindowSize(ImVec2(820, 640), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Journal");
    if (ImGui::Begin("Journal", &app.showJournal)) {
        SetFocusedPanel(app, "Journal");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() && ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showJournal = false;
        }
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput) {
            bool ctrl = ImGui::GetIO().KeyCtrl;
            if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket) || (ctrl && ImGui::IsKeyPressed(ImGuiKey_LeftArrow))) ShiftJournalMonth(app, -1);
            if (ImGui::IsKeyPressed(ImGuiKey_RightBracket) || (ctrl && ImGui::IsKeyPressed(ImGuiKey_RightArrow))) ShiftJournalMonth(app, 1);
            if (ImGui::IsKeyPressed(ImGuiKey_T)) GoJournalToday(app);
            if (ImGui::IsKeyPressed(ImGuiKey_N)) app.journalFocusNotes = true;
            if (ImGui::IsKeyPressed(ImGuiKey_Slash)) app.journalFocusWornFilter = true;
            if (ImGui::IsKeyPressed(ImGuiKey_Enter)) app.journalFocusWorn = true;
            bool calFocused = !app.journalFocusWorn && !app.journalFocusNotes && !app.journalFocusWornFilter;
            if (calFocused) {
                if (ImGui::IsKeyPressed(ImGuiKey_H) || ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) ShiftJournalDay(app, -1);
                if (ImGui::IsKeyPressed(ImGuiKey_L) || ImGui::IsKeyPressed(ImGuiKey_RightArrow)) ShiftJournalDay(app, 1);
                if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) ShiftJournalDay(app, -7);
                if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) ShiftJournalDay(app, 7);
                if (ImGui::IsKeyPressed(ImGuiKey_G)) {
                    if (ImGui::GetIO().KeyShift) ShiftJournalDay(app, DaysInMonth(app.journalYear, app.journalMonth) - app.journalSelectedDay);
                    else ShiftJournalDay(app, 1 - app.journalSelectedDay);
                }
            }
        }

        // Layout: calendar left (resizable), day details right
        const float minCalW = 250.0f;
        const float maxCalW = std::max(minCalW, ImGui::GetContentRegionAvail().x - 300.0f);
        float calW = std::clamp(app.journalCalWidth, minCalW, maxCalW);
        float panelH = ImGui::GetContentRegionAvail().y;

        FocusPaletteSectionChild(app, "Journal/Calendar");
        ImGui::BeginChild("##calpane", ImVec2(calW, panelH), true);
        // Month navigation
        if (ImGui::Button("<##prevMonth")) ShiftJournalMonth(app, -1);
        ImGui::SameLine();
        ImGui::Text("%s %d", MonthName(app.journalMonth), app.journalYear);
        ImGui::SameLine();
        if (ImGui::Button(">##nextMonth")) ShiftJournalMonth(app, 1);
        ImGui::SameLine();
        if (ImGui::Button("Today")) GoJournalToday(app);

        ImGui::Separator();

        static const char* dow[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(2.0f, 2.0f));
        if (ImGui::BeginTable("##calendar", 7, ImGuiTableFlags_BordersInner | ImGuiTableFlags_SizingStretchSame)) {
            for (int i = 0; i < 7; ++i)
                ImGui::TableSetupColumn(dow[i], ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();
            int firstDow = DayOfWeek(app.journalYear, app.journalMonth, 1); // 0=Sun
            int dim = DaysInMonth(app.journalYear, app.journalMonth);
            int cell = 0;
            for (int i = 0; i < firstDow; ++i) {
                ImGui::TableNextColumn();
                ImGui::Dummy(ImVec2(0, 48));
                cell++;
            }
            for (int day = 1; day <= dim; ++day) {
                ImGui::TableNextColumn();
                std::string date = DateKey(app.journalYear, app.journalMonth, day);
                JournalEntry* je = FindJournalEntry(app, date);
                bool isSelected = (app.journalSelectedDay == day);

                ImGui::PushID(day);
                ImVec4 btnCol = isSelected ? ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive) : ImGui::GetStyleColorVec4(ImGuiCol_Button);
                ImGui::PushStyleColor(ImGuiCol_Button, btnCol);
                if (ImGui::Button(std::to_string(day).c_str(), ImVec2(-1, 20))) {
                    app.journalSelectedDay = day;
                    LoadJournalNotesToBuffer(app, date);
                }
                ImGui::PopStyleColor();

                if (je && !je->watchIds.empty()) {
                    float cellW = std::max(12.0f, ImGui::GetContentRegionAvail().x);
                    float thumb = std::clamp((cellW - 2.0f) * 0.5f, 10.0f, 18.0f);
                    int shown = 0;
                    for (auto& wid : je->watchIds) {
                        if (shown >= 2) break;
                        Watch* w = FindWatch(app, wid);
                        if (w && w->texture) {
                            if (shown > 0) ImGui::SameLine(0.0f, 2.0f);
                            ImGui::Image((ImTextureID)(intptr_t)w->texture, ImVec2(thumb, thumb));
                            shown++;
                        }
                    }
                    if (shown == 0) ImGui::TextDisabled("%zu worn", je->watchIds.size());
                    else if ((int)je->watchIds.size() > shown) {
                        if (shown == 1) ImGui::SameLine(0.0f, 4.0f);
                        ImGui::TextDisabled("+%zu", je->watchIds.size() - shown);
                    } else {
                        ImGui::Dummy(ImVec2(1, thumb));
                    }
                } else {
                    ImGui::Dummy(ImVec2(1, 18));
                }
                ImGui::PopID();
                cell++;
            }
            ImGui::EndTable();
        }
        ImGui::PopStyleVar();
        ImGui::EndChild();

        // Draggable splitter to resize calendar width (double-click resets)
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::InvisibleButton("##calresize", ImVec2(6.0f, panelH));
        bool splitHovered = ImGui::IsItemHovered();
        bool splitActive = ImGui::IsItemActive();
        bool splitDeactivated = ImGui::IsItemDeactivated();
        bool splitDoubleClick = splitHovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
        if (splitHovered || splitActive) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (splitActive) {
            app.journalCalWidth = std::clamp(calW + ImGui::GetIO().MouseDelta.x, minCalW, maxCalW);
        }
        if (splitDoubleClick) {
            app.journalCalWidth = std::clamp(330.0f, minCalW, maxCalW);
        }
        if (splitDeactivated || splitDoubleClick) SaveCollection(app);

        ImVec2 gripMin = ImGui::GetItemRectMin();
        ImVec2 gripMax = ImGui::GetItemRectMax();
        ImU32 gripCol = ImGui::GetColorU32(splitActive ? ImGuiCol_SeparatorActive : (splitHovered ? ImGuiCol_SeparatorHovered : ImGuiCol_Separator));
        float midX = (gripMin.x + gripMax.x) * 0.5f;
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(midX - 1.0f, gripMin.y), ImVec2(midX + 1.0f, gripMax.y), gripCol);
        if (splitHovered && !splitActive) ImGui::SetTooltip("Drag to resize calendar (double-click to reset)");

        ImGui::SameLine(0.0f, 0.0f);

        // Day detail
        FocusPaletteSectionChild(app, "Journal/Day details");
        ImGui::BeginChild("##daydetail", ImVec2(0, 0), true);
        std::string selectedDate = DateKey(app.journalYear, app.journalMonth, app.journalSelectedDay);
        ImGui::Text("Date: %s", selectedDate.c_str());
        ImGui::Separator();

        JournalEntry& entry = GetOrCreateJournalEntry(app, selectedDate);
        if (std::none_of(app.watches.begin(), app.watches.end(), [](const Watch& w) { return !w.wishlist; })) {
            ImGui::Text("Worn watches:");
            ImGui::TextDisabled("No watches in collection.");
        } else {
            std::string filter = Trim(app.journalWornFilter);
            std::vector<int> filtered;
            filtered.reserve(app.watches.size());
            for (int i = 0; i < (int)app.watches.size(); ++i) {
                if (!app.watches[i].wishlist && (filter.empty() || DbRowMatches(app.watches[i], filter)))
                    filtered.push_back(i);
            }

            ImGui::Text("Worn watches:");
            if (!filter.empty()) {
                ImGui::SameLine();
                ImGui::TextDisabled("(%zu of %zu match)", filtered.size(), app.watches.size());
            }

            float clearBtnW = ImGui::CalcTextSize("Clear").x + ImGui::GetStyle().FramePadding.x * 2.0f;
            ImGui::SetNextItemWidth(std::max(60.0f, ImGui::GetContentRegionAvail().x - clearBtnW - ImGui::GetStyle().ItemSpacing.x));
            if (app.journalFocusWornFilter) { ImGui::SetKeyboardFocusHere(); app.journalFocusWornFilter = false; }
            bool filterChanged = ImGui::InputTextWithHint("##jwornfilter", "Filter watches... (/ to focus)", app.journalWornFilter, sizeof(app.journalWornFilter));
            bool filterActive = ImGui::IsItemActive();
            bool filterEnter = ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Enter, false);
            bool filterDown = filterActive && ImGui::IsKeyPressed(ImGuiKey_DownArrow);
            bool filterUp = filterActive && ImGui::IsKeyPressed(ImGuiKey_UpArrow);
            ImGui::SameLine();
            if (ImGui::Button("Clear##jwornfilter")) {
                app.journalWornFilter[0] = '\0';
                filterChanged = true;
            }

            if (filterChanged) app.journalWornSelection = 0;
            int maxSel = std::max(0, (int)filtered.size() - 1);
            app.journalWornSelection = std::clamp(app.journalWornSelection, 0, maxSel);

            if (filterActive && !filtered.empty()) {
                if (filterDown) app.journalWornSelection = std::min(app.journalWornSelection + 1, (int)filtered.size() - 1);
                if (filterUp) app.journalWornSelection = std::max(app.journalWornSelection - 1, 0);
            }
            if (filterEnter) app.journalFocusWorn = true;

            if (app.journalFocusWorn) { ImGui::SetNextWindowFocus(); app.journalFocusWorn = false; }
            FocusPaletteSectionChild(app, "Journal/Worn watches");
            ImGui::BeginChild("##wornlist", ImVec2(0, 180), true);
            bool wornFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput;
            bool wornNav = false;
            if (wornFocused && !filtered.empty()) {
                if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                    app.journalWornSelection = std::min(app.journalWornSelection + 1, (int)filtered.size() - 1);
                    wornNav = true;
                }
                if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                    app.journalWornSelection = std::max(app.journalWornSelection - 1, 0);
                    wornNav = true;
                }
                if (ImGui::IsKeyPressed(ImGuiKey_Space) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
                    if (app.journalWornSelection >= 0 && app.journalWornSelection < (int)filtered.size())
                        ToggleJournalWatch(app, entry, app.watches[filtered[app.journalWornSelection]].id);
                }
            }
            if (filtered.empty()) {
                ImGui::TextDisabled("No watches match filter.");
            }
            for (int row = 0; row < (int)filtered.size(); ++row) {
                int wi = filtered[row];
                auto& w = app.watches[wi];
                bool worn = std::find(entry.watchIds.begin(), entry.watchIds.end(), w.id) != entry.watchIds.end();
                std::string label = WatchLabel(w) + "##jw" + w.id;

                if (wornFocused && app.journalWornSelection == row) {
                    ImVec2 rowPos = ImGui::GetCursorScreenPos();
                    float rowW = ImGui::GetContentRegionAvail().x;
                    float rowH = ImGui::GetFrameHeight();
                    ImGui::GetWindowDrawList()->AddRectFilled(rowPos, ImVec2(rowPos.x + rowW, rowPos.y + rowH),
                                                             ImGui::GetColorU32(ImGuiCol_Header));
                }

                if (ImGui::Checkbox(label.c_str(), &worn)) {
                    app.journalWornSelection = row;
                    ToggleJournalWatch(app, entry, w.id);
                }
                if (app.journalWornSelection == row && (wornNav || !ImGui::IsItemVisible()))
                    ImGui::SetScrollHereY(0.5f);
                // show small thumbnail inline
                if (w.texture) {
                    ImGui::SameLine();
                    ImGui::Image((ImTextureID)(intptr_t)w.texture, ImVec2(20, 20));
                }
            }
            ImGui::EndChild();
        }

        ImGui::Text("Notes:");
        if (app.journalFocusNotes) { ImGui::SetKeyboardFocusHere(); app.journalFocusNotes = false; }
        if (ImGui::InputTextMultiline("##jnotes", app.journalNotes, sizeof(app.journalNotes), ImVec2(-1, 140))) {
            entry.notes = app.journalNotes;
            SaveCollection(app);
        }

        // Show selected day's watches with larger thumbnails
        if (!entry.watchIds.empty()) {
            ImGui::Separator();
            ImGui::Text("On wrist:");
            for (auto& wid : entry.watchIds) {
                Watch* w = FindWatch(app, wid);
                if (!w) continue;
                ImGui::BeginGroup();
                if (w->texture && w->imageWidth > 0 && w->imageHeight > 0) {
                    float thumb = 64.0f;
                    float scale = thumb / (float)w->imageHeight;
                    float dw = (float)w->imageWidth * scale;
                    ImGui::Image((ImTextureID)(intptr_t)w->texture, ImVec2(dw, thumb));
                }
                std::string nm = w->brand;
                if (!w->model.empty()) { if (!nm.empty()) nm += " "; nm += w->model; }
                ImGui::TextWrapped("%s", nm.empty() ? "(untitled)" : nm.c_str());
                ImGui::EndGroup();
                ImGui::SameLine();
            }
            ImGui::NewLine();
        }

        ImGui::EndChild();
    }
    ImGui::End();
}

struct TrendWatchRow {
    int watchIndex = -1;
    int days = 0;
    int months[12] = {};
};

static std::string CaseSizeBucket(const std::string& caseSize) {
    double mm = 0.0;
    if (!ParseCaseSizeMm(caseSize, mm)) return "Unspecified";
    if (mm < 36.0) return "<36mm";
    if (mm < 38.0) return "36-37mm";
    if (mm < 40.0) return "38-39mm";
    if (mm < 42.0) return "40-41mm";
    if (mm < 44.0) return "42-43mm";
    return "44mm+";
}

static bool TrendStyleMatches(const AppState& app, const Watch& w) {
    return !w.wishlist && (app.trendStyleFilter.empty() || w.style == app.trendStyleFilter);
}

static void DrawTrendsMostWorn(AppState& app, int year) {
    std::string prefix = std::to_string(year) + "-";
    int allowedCount = 0;
    for (const auto& w : app.watches) if (TrendStyleMatches(app, w)) allowedCount++;
    std::vector<TrendWatchRow> rows(app.watches.size());
    for (size_t i = 0; i < app.watches.size(); ++i) rows[i].watchIndex = (int)i;
    int monthlyTotals[12] = {};
    int totalDays = 0;
    for (const auto& e : app.journal) {
        if (!IsValidDateKey(e.date) || e.date.compare(0, 5, prefix) != 0) continue;
        int month = std::atoi(e.date.substr(5, 2).c_str());
        if (month < 1 || month > 12) continue;
        std::vector<std::string> seen;
        for (const auto& wid : e.watchIds) {
            if (std::find(seen.begin(), seen.end(), wid) != seen.end()) continue;
            seen.push_back(wid);
            for (size_t i = 0; i < app.watches.size(); ++i) {
                if (app.watches[i].id == wid) {
                    if (TrendStyleMatches(app, app.watches[i])) {
                        rows[i].days++;
                        rows[i].months[month - 1]++;
                        monthlyTotals[month - 1]++;
                        totalDays++;
                    }
                    break;
                }
            }
        }
    }
    std::vector<int> order;
    for (int i = 0; i < (int)rows.size(); ++i)
        if (rows[i].days > 0) order.push_back(i);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (rows[a].days != rows[b].days) return rows[a].days > rows[b].days;
        return WatchLabel(app.watches[a]) < WatchLabel(app.watches[b]);
    });
    int maxDays = 1;
    for (int i : order) maxDays = std::max(maxDays, rows[i].days);
    int maxMonth = 1;
    for (int m = 0; m < 12; ++m) maxMonth = std::max(maxMonth, monthlyTotals[m]);

    const char* mLabels[12] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
    const ThemeDef& t = kThemes[app.activeTheme];
    ImU32 accentU32 = ImGui::ColorConvertFloat4ToU32(t.accent);
    ImU32 frameU32 = ImGui::ColorConvertFloat4ToU32(t.frame);
    ImU32 borderU32 = ImGui::ColorConvertFloat4ToU32(AlphaColor(t.border, 0.7f));
    ImU32 textU32 = ImGui::ColorConvertFloat4ToU32(t.text);

    ImGui::TextDisabled("(%d wear-days logged, %d worn, %d unworn)",
                        totalDays, (int)order.size(), allowedCount - (int)order.size());
    ImGui::Separator();

    FocusPaletteSectionChild(app, "CollectionTrends/Charts");
    ImGui::BeginChild("##trendsbars", ImVec2(-330, 0), true);
    ImGui::TextUnformatted("Most Worn Watches");
    ImGui::Separator();
    if (order.empty()) {
        ImGui::TextDisabled("No wear days logged for %d yet.", year);
        ImGui::TextDisabled("Open the Journal to mark which watches you wore.");
    } else {
        float labelW = 210.0f, countW = 88.0f;
        for (int i : order) {
            const TrendWatchRow& r = rows[i];
            std::string label = WatchLabel(app.watches[i]);
            ImVec2 pos = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            float barArea = std::max(40.0f, w - labelW - countW);
            float barW = barArea * (float)r.days / (float)maxDays;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + labelW - 4, pos.y + 24), true);
            dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, label.c_str());
            dl->PopClipRect();
            dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2),
                              ImVec2(pos.x + labelW + barW, pos.y + 20), accentU32);
            dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2),
                        ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
            char countBuf[64];
            snprintf(countBuf, sizeof(countBuf), "%d  (%d%%)", r.days, (int)(100.0 * r.days / (totalDays > 0 ? totalDays : 1)));
            dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, countBuf);
            ImGui::PushID(i);
            ImGui::InvisibleButton("##trendbar", ImVec2(w, 24.0f));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s: %d day(s) worn in %d", label.c_str(), r.days, year);
            if (ImGui::IsItemClicked()) {
                app.selectedIndex = i;
                SetStatus(app, "Selected " + label);
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::SameLine();
    FocusPaletteSectionChild(app, "CollectionTrends/Charts");
    ImGui::BeginChild("##trendsmonthly", ImVec2(0, 0), true);
    ImGui::TextUnformatted("Wear Days by Month");
    ImGui::Separator();
    {
        float w = ImGui::GetContentRegionAvail().x;
        float chartH = 150.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(w, chartH));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + chartH), frameU32);
        float slot = (w - 16.0f) / 12.0f;
        float barW = slot * 0.62f;
        for (int m = 0; m < 12; ++m) {
            float h = (chartH - 28.0f) * (float)monthlyTotals[m] / (float)maxMonth;
            ImVec2 a(pos.x + 8 + m * slot + (slot - barW) * 0.5f, pos.y + chartH - 20.0f - h);
            ImVec2 b(a.x + barW, pos.y + chartH - 20.0f);
            if (h > 0.0f) dl->AddRectFilled(a, b, accentU32);
            dl->AddText(ImVec2(a.x, pos.y + chartH - 16.0f), textU32, mLabels[m]);
            ImGui::PushID(m);
            ImGui::SetCursorScreenPos(ImVec2(pos.x + 8 + m * slot, pos.y));
            ImGui::InvisibleButton("##trendmonth", ImVec2(slot, chartH));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s %d: %d wear-day(s)", mLabels[m], year, monthlyTotals[m]);
            ImGui::PopID();
        }
        ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + chartH + 8.0f));
    }
    ImGui::Spacing();
    ImGui::TextUnformatted("Monthly Breakdown (Top 8)");
    ImGui::Separator();
    if (!order.empty()) {
        int maxCell = 1;
        int n = std::min(8, (int)order.size());
        for (int k = 0; k < n; ++k)
            for (int m = 0; m < 12; ++m) maxCell = std::max(maxCell, rows[order[k]].months[m]);
        float w = ImGui::GetContentRegionAvail().x;
        float labelW = 130.0f;
        float cellW = std::max(12.0f, (w - labelW) / 12.0f);
        float cellH = 22.0f;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 hdr = ImGui::GetCursorScreenPos();
        for (int m = 0; m < 12; ++m)
            dl->AddText(ImVec2(hdr.x + labelW + m * cellW + 4, hdr.y + 2), textU32, mLabels[m]);
        ImGui::Dummy(ImVec2(w, 18.0f + (float)n * (cellH + 2.0f)));
        for (int k = 0; k < n; ++k) {
            const TrendWatchRow& r = rows[order[k]];
            std::string label = WatchLabel(app.watches[order[k]]);
            ImVec2 rowPos(hdr.x, hdr.y + 18.0f + k * (cellH + 2.0f));
            dl->PushClipRect(ImVec2(rowPos.x, rowPos.y), ImVec2(rowPos.x + labelW - 4, rowPos.y + cellH), true);
            dl->AddText(ImVec2(rowPos.x, rowPos.y + 3), textU32, label.c_str());
            dl->PopClipRect();
            for (int m = 0; m < 12; ++m) {
                float intensity = (float)r.months[m] / (float)maxCell;
                ImVec4 col = MixColor(t.frame, t.accent, 0.12f + 0.88f * intensity);
                ImVec2 a(rowPos.x + labelW + m * cellW + 1, rowPos.y + 1);
                ImVec2 b(rowPos.x + labelW + (m + 1) * cellW - 1, rowPos.y + cellH - 1);
                dl->AddRectFilled(a, b, ImGui::ColorConvertFloat4ToU32(col));
                dl->AddRect(a, b, borderU32);
                if (r.months[m] > 0) {
                    char num[16];
                    snprintf(num, sizeof(num), "%d", r.months[m]);
                    dl->AddText(ImVec2(a.x + 4, rowPos.y + 3), textU32, num);
                }
                ImGui::PushID(k * 12 + m);
                ImGui::SetCursorScreenPos(ImVec2(a.x - 1, rowPos.y));
                ImGui::InvisibleButton("##trendcell", ImVec2(cellW, cellH));
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s - %s %d: %d day(s)", label.c_str(), mLabels[m], year, r.months[m]);
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();
}

static void DrawTrendsCaseSize(AppState& app, int year) {
    struct Bucket { std::string name; int count = 0; int wornDays = 0; std::vector<int> watchIndices; };
    std::vector<Bucket> buckets;
    auto getBucket = [&](const std::string& name) -> Bucket& {
        for (auto& b : buckets) if (b.name == name) return b;
        buckets.push_back({name, 0, 0, {}});
        return buckets.back();
    };
    // fixed order
    const char* orderNames[] = { "<36mm", "36-37mm", "38-39mm", "40-41mm", "42-43mm", "44mm+", "Unspecified" };
    for (const char* n : orderNames) getBucket(n);

    // count watches per bucket
    for (int i = 0; i < (int)app.watches.size(); ++i) {
        if (!TrendStyleMatches(app, app.watches[i])) continue;
        std::string b = CaseSizeBucket(app.watches[i].caseSize);
        Bucket& bk = getBucket(b);
        bk.count++;
        bk.watchIndices.push_back(i);
    }

    // wear days per bucket for selected year
    std::string prefix = std::to_string(year) + "-";
    for (const auto& e : app.journal) {
        if (!IsValidDateKey(e.date) || e.date.compare(0, 5, prefix) != 0) continue;
        std::vector<std::string> seen;
        for (const auto& wid : e.watchIds) {
            if (std::find(seen.begin(), seen.end(), wid) != seen.end()) continue;
            seen.push_back(wid);
            for (size_t i = 0; i < app.watches.size(); ++i) {
                if (app.watches[i].id == wid) {
                    if (TrendStyleMatches(app, app.watches[i])) {
                        std::string b = CaseSizeBucket(app.watches[i].caseSize);
                        getBucket(b).wornDays++;
                    }
                    break;
                }
            }
        }
    }

    // reorder buckets to fixed order and drop empty unspecified at end if empty
    std::vector<Bucket> ordered;
    for (const char* n : orderNames) {
        for (auto& b : buckets) if (b.name == n) { ordered.push_back(b); break; }
    }
    if (!ordered.empty() && ordered.back().name == "Unspecified" && ordered.back().count == 0 && ordered.back().wornDays == 0)
        ordered.pop_back();

    int maxCount = 1, maxWorn = 1, total = 0, totalWorn = 0;
    for (auto& b : ordered) { maxCount = std::max(maxCount, b.count); maxWorn = std::max(maxWorn, b.wornDays); total += b.count; totalWorn += b.wornDays; }

    const ThemeDef& t = kThemes[app.activeTheme];
    ImU32 accentU32 = ImGui::ColorConvertFloat4ToU32(t.accent);
    ImU32 accent2U32 = ImGui::ColorConvertFloat4ToU32(MixColor(t.accent, t.text, 0.35f));
    ImU32 frameU32 = ImGui::ColorConvertFloat4ToU32(t.frame);
    ImU32 borderU32 = ImGui::ColorConvertFloat4ToU32(AlphaColor(t.border, 0.7f));
    ImU32 textU32 = ImGui::ColorConvertFloat4ToU32(t.text);
    ImU32 textDimU32 = ImGui::ColorConvertFloat4ToU32(MixColor(t.text, t.bg, 0.45f));

    ImGui::TextDisabled("Collection size distribution + wear preference by case size (%d)", year);
    ImGui::Separator();

    FocusPaletteSectionChild(app, "CollectionTrends/Charts");
    ImGui::BeginChild("##casesizeleft", ImVec2(-330, 0), true);
    ImGui::TextUnformatted("Case Size in Collection");
    ImGui::Separator();
    if (total == 0) {
        ImGui::TextDisabled("No watches in collection.");
    } else {
        float labelW = 90.0f, countW = 80.0f;
        for (size_t bi = 0; bi < ordered.size(); ++bi) {
            auto& b = ordered[bi];
            ImVec2 pos = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            float barArea = std::max(40.0f, w - labelW - countW);
            float barW = barArea * (float)b.count / (float)maxCount;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, b.name.c_str());
            dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barW, pos.y + 20), accentU32);
            dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
            char buf[64]; snprintf(buf, sizeof(buf), "%d  (%d%%)", b.count, (int)(100.0 * b.count / total));
            dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, buf);
            ImGui::PushID((int)bi);
            ImGui::InvisibleButton("##csbar", ImVec2(w, 24.0f));
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::Text("%s: %d watch(es)", b.name.c_str(), b.count);
                for (int wi : b.watchIndices) ImGui::BulletText("%s", WatchLabel(app.watches[wi]).c_str());
                ImGui::EndTooltip();
            }
            if (ImGui::IsItemClicked() && !b.watchIndices.empty()) {
                app.selectedIndex = b.watchIndices[0];
                SetStatus(app, "Selected " + WatchLabel(app.watches[app.selectedIndex]));
            }
            ImGui::PopID();
        }
    }

    ImGui::Spacing();
    ImGui::TextUnformatted("Wear Days by Case Size");
    ImGui::Separator();
    if (totalWorn == 0) {
        ImGui::TextDisabled("No wear data for %d.", year);
    } else {
        float labelW = 90.0f, countW = 80.0f;
        for (size_t bi = 0; bi < ordered.size(); ++bi) {
            auto& b = ordered[bi];
            ImVec2 pos = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            float barArea = std::max(40.0f, w - labelW - countW);
            float barW = barArea * (float)b.wornDays / (float)maxWorn;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, b.name.c_str());
            dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barW, pos.y + 20), accent2U32);
            dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
            char buf[64]; snprintf(buf, sizeof(buf), "%d  (%d%%)", b.wornDays, (int)(100.0 * b.wornDays / totalWorn));
            dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, buf);
            ImGui::PushID((int)bi + 100);
            ImGui::InvisibleButton("##cswbar", ImVec2(w, 24.0f));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %d wear-day(s) in %d", b.name.c_str(), b.wornDays, year);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();

    ImGui::SameLine();
    FocusPaletteSectionChild(app, "CollectionTrends/Charts");
    ImGui::BeginChild("##casesizeright", ImVec2(0, 0), true);
    ImGui::TextUnformatted("Size vs. Wear (Collection)");
    ImGui::Separator();
    // Simple scatter-like chart: x = case size, y = wear days (this year), one point per watch with known size
    struct Pt { float mm; float days; int idx; };
    std::vector<Pt> pts;
    for (int i = 0; i < (int)app.watches.size(); ++i) {
        if (!TrendStyleMatches(app, app.watches[i])) continue;
        double mm = 0.0;
        if (!ParseCaseSizeMm(app.watches[i].caseSize, mm)) continue;
        int days = 0;
        for (const auto& e : app.journal) {
            if (!IsValidDateKey(e.date) || e.date.compare(0, 5, prefix) != 0) continue;
            if (std::find(e.watchIds.begin(), e.watchIds.end(), app.watches[i].id) != e.watchIds.end()) days++;
        }
        pts.push_back({(float)mm, (float)days, i});
    }
    if (pts.empty()) {
        ImGui::TextDisabled("No watches with a numeric case size.");
        ImGui::TextDisabled("Set Case Size (e.g. 40mm) to see this chart.");
    } else {
        float minMm = pts[0].mm, maxMm = pts[0].mm, maxDaysF = 1.0f;
        for (auto& p : pts) { minMm = std::min(minMm, p.mm); maxMm = std::max(maxMm, p.mm); maxDaysF = std::max(maxDaysF, p.days); }
        if (maxMm - minMm < 1.0f) { minMm -= 1.0f; maxMm += 1.0f; }
        minMm = std::floor(minMm - 1.0f); maxMm = std::ceil(maxMm + 1.0f);
        maxDaysF = std::ceil(maxDaysF + 1.0f);

        float w = ImGui::GetContentRegionAvail().x;
        float h = 220.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(w, h + 30.0f));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p0(pos.x + 38, pos.y + 10);
        ImVec2 p1(pos.x + w - 10, pos.y + h - 20);
        dl->AddRectFilled(p0, p1, frameU32);
        dl->AddRect(p0, p1, borderU32);
        // y grid
        for (int g = 0; g <= 4; ++g) {
            float tval = (maxDaysF * g / 4.0f);
            float y = p1.y - (p1.y - p0.y) * (tval / maxDaysF);
            dl->AddLine(ImVec2(p0.x, y), ImVec2(p1.x, y), borderU32);
            char lab[32]; snprintf(lab, sizeof(lab), "%d", (int)std::round(tval));
            dl->AddText(ImVec2(pos.x + 4, y - 6), textDimU32, lab);
        }
        // x labels
        for (int g = 0; g <= 4; ++g) {
            float mm = minMm + (maxMm - minMm) * g / 4.0f;
            float x = p0.x + (p1.x - p0.x) * ((mm - minMm) / (maxMm - minMm));
            dl->AddLine(ImVec2(x, p0.y), ImVec2(x, p1.y), borderU32);
            char lab[32]; snprintf(lab, sizeof(lab), "%.0f", mm);
            dl->AddText(ImVec2(x - 8, p1.y + 4), textDimU32, lab);
        }
        dl->AddText(ImVec2((p0.x + p1.x) * 0.5f - 30, p1.y + 16), textDimU32, "Case size (mm)");
        // points
        for (size_t pi = 0; pi < pts.size(); ++pi) {
            auto& p = pts[pi];
            float x = p0.x + (p1.x - p0.x) * ((p.mm - minMm) / (maxMm - minMm));
            float y = p1.y - (p1.y - p0.y) * (p.days / maxDaysF);
            dl->AddCircleFilled(ImVec2(x, y), 5.0f, accentU32);
            dl->AddCircle(ImVec2(x, y), 5.0f, borderU32);
            ImGui::SetCursorScreenPos(ImVec2(x - 6, y - 6));
            ImGui::PushID((int)pi + 1000);
            ImGui::InvisibleButton("##pt", ImVec2(12, 12));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s\n%.1fmm, %d wear-day(s) in %d", WatchLabel(app.watches[p.idx]).c_str(), p.mm, (int)p.days, year);
            if (ImGui::IsItemClicked()) {
                app.selectedIndex = p.idx;
                SetStatus(app, "Selected " + WatchLabel(app.watches[p.idx]));
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

static void DrawTrendsStyle(AppState& app, int year) {
    struct Bucket { std::string name; int count = 0; int wornDays = 0; std::vector<int> watchIndices; };
    std::vector<Bucket> buckets;
    auto getBucket = [&](const std::string& name) -> Bucket& {
        for (auto& b : buckets) if (b.name == name) return b;
        buckets.push_back({name, 0, 0, {}});
        return buckets.back();
    };
    for (const auto& s : DistinctWatchStyles(app)) getBucket(s);
    bool hasUnspecified = false;
    for (const auto& w : app.watches) {
        if (!TrendStyleMatches(app, w)) continue;
        if (w.style.empty()) hasUnspecified = true;
    }
    if (hasUnspecified) getBucket("(Unspecified)");

    for (int i = 0; i < (int)app.watches.size(); ++i) {
        if (!TrendStyleMatches(app, app.watches[i])) continue;
        Bucket& bk = getBucket(app.watches[i].style.empty() ? "(Unspecified)" : app.watches[i].style);
        bk.count++;
        bk.watchIndices.push_back(i);
    }

    std::string prefix = std::to_string(year) + "-";
    for (const auto& e : app.journal) {
        if (!IsValidDateKey(e.date) || e.date.compare(0, 5, prefix) != 0) continue;
        std::vector<std::string> seen;
        for (const auto& wid : e.watchIds) {
            if (std::find(seen.begin(), seen.end(), wid) != seen.end()) continue;
            seen.push_back(wid);
            for (size_t i = 0; i < app.watches.size(); ++i) {
                if (app.watches[i].id == wid) {
                    if (TrendStyleMatches(app, app.watches[i])) {
                        std::string s = app.watches[i].style.empty() ? "(Unspecified)" : app.watches[i].style;
                        getBucket(s).wornDays++;
                    }
                    break;
                }
            }
        }
    }

    int maxCount = 1, maxWorn = 1, total = 0, totalWorn = 0;
    for (auto& b : buckets) { maxCount = std::max(maxCount, b.count); maxWorn = std::max(maxWorn, b.wornDays); total += b.count; totalWorn += b.wornDays; }

    const ThemeDef& t = kThemes[app.activeTheme];
    ImU32 accentU32 = ImGui::ColorConvertFloat4ToU32(t.accent);
    ImU32 accent2U32 = ImGui::ColorConvertFloat4ToU32(MixColor(t.accent, t.text, 0.35f));
    ImU32 borderU32 = ImGui::ColorConvertFloat4ToU32(AlphaColor(t.border, 0.7f));
    ImU32 textU32 = ImGui::ColorConvertFloat4ToU32(t.text);

    ImGui::TextDisabled("Style distribution and wear preference by style (%d)", year);
    ImGui::Separator();

    FocusPaletteSectionChild(app, "CollectionTrends/Charts");
    ImGui::BeginChild("##styleleft", ImVec2(-330, 0), true);
    ImGui::TextUnformatted("Style in Collection");
    ImGui::Separator();
    if (total == 0) {
        ImGui::TextDisabled("No watches in this selection.");
    } else {
        float labelW = 140.0f, countW = 80.0f;
        for (size_t bi = 0; bi < buckets.size(); ++bi) {
            auto& b = buckets[bi];
            ImVec2 pos = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            float barArea = std::max(40.0f, w - labelW - countW);
            float barW = barArea * (float)b.count / (float)maxCount;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + labelW - 4, pos.y + 24), true);
            dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, b.name.c_str());
            dl->PopClipRect();
            dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barW, pos.y + 20), accentU32);
            dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
            char buf[64]; snprintf(buf, sizeof(buf), "%d  (%d%%)", b.count, (int)(100.0 * b.count / total));
            dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, buf);
            ImGui::PushID((int)bi);
            ImGui::InvisibleButton("##stylebar", ImVec2(w, 24.0f));
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::Text("%s: %d watch(es)", b.name.c_str(), b.count);
                for (int wi : b.watchIndices) ImGui::BulletText("%s", WatchLabel(app.watches[wi]).c_str());
                ImGui::EndTooltip();
            }
            if (ImGui::IsItemClicked() && !b.watchIndices.empty()) {
                app.selectedIndex = b.watchIndices[0];
                SetStatus(app, "Selected " + WatchLabel(app.watches[app.selectedIndex]));
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::SameLine();
    FocusPaletteSectionChild(app, "CollectionTrends/Charts");
    ImGui::BeginChild("##styleright", ImVec2(0, 0), true);
    ImGui::TextUnformatted("Wear Days by Style");
    ImGui::Separator();
    if (totalWorn == 0) {
        ImGui::TextDisabled("No wear data for %d.", year);
    } else {
        float labelW = 140.0f, countW = 80.0f;
        for (size_t bi = 0; bi < buckets.size(); ++bi) {
            auto& b = buckets[bi];
            ImVec2 pos = ImGui::GetCursorScreenPos();
            float w = ImGui::GetContentRegionAvail().x;
            float barArea = std::max(40.0f, w - labelW - countW);
            float barW = barArea * (float)b.wornDays / (float)maxWorn;
            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + labelW - 4, pos.y + 24), true);
            dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, b.name.c_str());
            dl->PopClipRect();
            dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barW, pos.y + 20), accent2U32);
            dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
            char buf[64]; snprintf(buf, sizeof(buf), "%d  (%d%%)", b.wornDays, (int)(100.0 * b.wornDays / totalWorn));
            dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, buf);
            ImGui::PushID((int)bi + 100);
            ImGui::InvisibleButton("##stylewbar", ImVec2(w, 24.0f));
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: %d wear-day(s) in %d", b.name.c_str(), b.wornDays, year);
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

static void DrawCollectionTrendsWindow(AppState& app) {
    if (!app.showCollectionTrends) return;
    std::time_t now = std::time(nullptr);
    std::tm* nowTm = std::localtime(&now);
    int currentYear = nowTm->tm_year + 1900;
    if (app.trendYear == 0) app.trendYear = currentYear;
    if (app.trendYear < 2000) app.trendYear = 2000;
    if (app.trendYear > currentYear + 1) app.trendYear = currentYear + 1;
    std::vector<std::string> styles = DistinctWatchStyles(app);
    if (!app.trendStyleFilter.empty() &&
        std::find(styles.begin(), styles.end(), app.trendStyleFilter) == styles.end())
        app.trendStyleFilter.clear();
    if (app.trendView < 0 || app.trendView > 2) app.trendView = 0;

    const ThemeDef& t = kThemes[app.activeTheme];
    (void)t;

    ImGui::SetNextWindowSize(ImVec2(1020, 700), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Collection Trends");
    if (ImGui::Begin("Collection Trends", &app.showCollectionTrends)) {
        SetFocusedPanel(app, "CollectionTrends");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() &&
            ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showCollectionTrends = false;
        }

        ImGui::TextUnformatted("Collection Trends");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(160);
        const char* views[] = { "Most Worn", "Case Size", "Style" };
        ImGui::Combo("##trendview", &app.trendView, views, IM_ARRAYSIZE(views));
        ImGui::SameLine();
        ImGui::SetNextItemWidth(160);
        if (ImGui::BeginCombo("##trendstyle", app.trendStyleFilter.empty() ? "All Styles" : app.trendStyleFilter.c_str())) {
            if (ImGui::Selectable("All Styles", app.trendStyleFilter.empty()))
                app.trendStyleFilter.clear();
            for (const auto& s : styles) {
                if (ImGui::Selectable(s.c_str(), app.trendStyleFilter == s))
                    app.trendStyleFilter = s;
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        if (ImGui::Button("-##yr")) app.trendYear--;
        ImGui::SameLine();
        ImGui::Text("%d", app.trendYear);
        ImGui::SameLine();
        if (ImGui::Button("+##yr")) app.trendYear++;
        ImGui::SameLine();
        if (ImGui::Button("This Year")) app.trendYear = currentYear;
        ImGui::SameLine();
        ImGui::TextDisabled("(based on Journal wear logs)");
        ImGui::Separator();

        if (app.trendView == 0) DrawTrendsMostWorn(app, app.trendYear);
        else if (app.trendView == 1) DrawTrendsCaseSize(app, app.trendYear);
        else DrawTrendsStyle(app, app.trendYear);
    }
    ImGui::End();
}

static bool ValueRowMatches(const AppState& app, const Watch& w, const std::string& filter) {
    if (w.wishlist) return false;
    if (!app.valueBrandFilter.empty() && w.brand != app.valueBrandFilter) return false;
    if (!app.valueStyleFilter.empty() && w.style != app.valueStyleFilter) return false;
    if (app.valueMovementFilter > 0 && w.movement != kMovementTypes[app.valueMovementFilter - 1]) return false;
    if (app.valueOnlyPriced && w.paidPrice <= 0.0) return false;
    return DbRowMatches(w, filter);
}

static void DrawCollectionValueWindow(AppState& app) {
    if (!app.showCollectionValue) return;
    std::string filter = Trim(app.valueFilter);

    std::vector<std::string> brands;
    for (const auto& w : app.watches) {
        if (w.wishlist || w.brand.empty()) continue;
        if (std::find(brands.begin(), brands.end(), w.brand) == brands.end()) brands.push_back(w.brand);
    }
    std::sort(brands.begin(), brands.end(), [](const std::string& a, const std::string& b) {
        return ToLower(a) < ToLower(b);
    });
    if (!app.valueBrandFilter.empty() && std::find(brands.begin(), brands.end(), app.valueBrandFilter) == brands.end())
        app.valueBrandFilter.clear();
    std::vector<std::string> styles = DistinctWatchStyles(app);
    if (!app.valueStyleFilter.empty() && std::find(styles.begin(), styles.end(), app.valueStyleFilter) == styles.end())
        app.valueStyleFilter.clear();
    if (app.valueMovementFilter < 0 || app.valueMovementFilter > kMovementTypeCount) app.valueMovementFilter = 0;
    if (app.valueSort < 0 || app.valueSort > 4) app.valueSort = 0;

    std::vector<int> rows;
    double totalPaid = 0.0;
    double totalResale = 0.0;
    int paidCount = 0;
    int resaleCount = 0;
    double maxPrice = 0.0;
    double maxResalePrice = 0.0;
    int maxIndex = -1;
    int maxResaleIndex = -1;
    for (int i = 0; i < (int)app.watches.size(); ++i) {
        const Watch& w = app.watches[i];
        if (!ValueRowMatches(app, w, filter)) continue;
        rows.push_back(i);
        if (w.paidPrice > 0.0) {
            totalPaid += w.paidPrice;
            paidCount++;
            if (w.paidPrice > maxPrice) { maxPrice = w.paidPrice; maxIndex = i; }
        }
        if (w.resalePrice > 0.0) {
            totalResale += w.resalePrice;
            resaleCount++;
            if (w.resalePrice > maxResalePrice) { maxResalePrice = w.resalePrice; maxResaleIndex = i; }
        }
    }
    std::sort(rows.begin(), rows.end(), [&](int a, int b) {
        const Watch& wa = app.watches[a];
        const Watch& wb = app.watches[b];
        if (app.valueSort == 1 && wa.paidPrice != wb.paidPrice) return wa.paidPrice > wb.paidPrice;
        if (app.valueSort == 2 && wa.paidPrice != wb.paidPrice) return wa.paidPrice < wb.paidPrice;
        if (app.valueSort == 3 && wa.resalePrice != wb.resalePrice) return wa.resalePrice > wb.resalePrice;
        if (app.valueSort == 4 && wa.resalePrice != wb.resalePrice) return wa.resalePrice < wb.resalePrice;
        return ToLower(WatchLabel(wa)) < ToLower(WatchLabel(wb));
    });

    size_t ownedCount = std::count_if(app.watches.begin(), app.watches.end(),
        [](const Watch& w) { return !w.wishlist; });
    ImGui::SetNextWindowSize(ImVec2(1120, 720), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Watch Collection Value");
    if (ImGui::Begin("Watch Collection Value", &app.showCollectionValue)) {
        SetFocusedPanel(app, "CollectionValue");
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::IsWindowDocked() &&
            ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showCollectionValue = false;
        }

        ImGui::SetNextItemWidth(220);
        ImGui::InputTextWithHint("##valuefilter", "Filter watches...", app.valueFilter, sizeof(app.valueFilter));
        ImGui::SameLine();
        int brandIdx = 0;
        for (int i = 0; i < (int)brands.size(); ++i)
            if (brands[i] == app.valueBrandFilter) { brandIdx = i + 1; break; }
        const char* brandPreview = brandIdx == 0 ? "All Brands" : brands[brandIdx - 1].c_str();
        ImGui::SetNextItemWidth(150);
        if (ImGui::BeginCombo("##valuebrand", brandPreview)) {
            if (ImGui::Selectable("All Brands", brandIdx == 0)) { app.valueBrandFilter.clear(); brandIdx = 0; }
            for (int i = 0; i < (int)brands.size(); ++i) {
                bool isSel = (brandIdx == i + 1);
                if (ImGui::Selectable(brands[i].c_str(), isSel)) { app.valueBrandFilter = brands[i]; brandIdx = i + 1; }
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(150);
        if (ImGui::BeginCombo("##valuestyle", app.valueStyleFilter.empty() ? "All Styles" : app.valueStyleFilter.c_str())) {
            if (ImGui::Selectable("All Styles", app.valueStyleFilter.empty()))
                app.valueStyleFilter.clear();
            for (const auto& s : styles) {
                if (ImGui::Selectable(s.c_str(), app.valueStyleFilter == s))
                    app.valueStyleFilter = s;
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        const char* mvPreview = app.valueMovementFilter == 0 ? "All Movements" : kMovementTypes[app.valueMovementFilter - 1];
        ImGui::SetNextItemWidth(160);
        if (ImGui::BeginCombo("##valuemovement", mvPreview)) {
            if (ImGui::Selectable("All Movements", app.valueMovementFilter == 0)) app.valueMovementFilter = 0;
            for (int i = 0; i < kMovementTypeCount; ++i) {
                bool isSel = (app.valueMovementFilter == i + 1);
                if (ImGui::Selectable(kMovementTypes[i], isSel)) app.valueMovementFilter = i + 1;
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::Checkbox("Only paid-priced", &app.valueOnlyPriced);
        ImGui::SameLine();
        const char* sortViews[] = { "Sort: Name", "Paid: High-Low", "Paid: Low-High", "Resale: High-Low", "Resale: Low-High" };
        ImGui::SetNextItemWidth(180);
        ImGui::Combo("##valuesort", &app.valueSort, sortViews, IM_ARRAYSIZE(sortViews));
        ImGui::SameLine();
        if (ImGui::Button("Reset##valuereset")) {
            app.valueFilter[0] = '\0';
            app.valueBrandFilter.clear();
            app.valueStyleFilter.clear();
            app.valueMovementFilter = 0;
            app.valueOnlyPriced = false;
            app.valueSort = 0;
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(%d of %zu collection watches)", (int)rows.size(), ownedCount);

        ImGui::Separator();
        ImGui::Text("Total Paid: %.2f", totalPaid);
        ImGui::SameLine();
        ImGui::TextDisabled("(%d priced, %d unpriced, avg paid %.2f)",
                            paidCount, (int)rows.size() - paidCount,
                            paidCount > 0 ? totalPaid / (double)paidCount : 0.0);
        ImGui::Text("Total Resale Value: %.2f", totalResale);
        ImGui::SameLine();
        ImGui::TextDisabled("(%d priced, %d unpriced)", resaleCount, (int)rows.size() - resaleCount);
        if (maxIndex >= 0)
            ImGui::TextDisabled("Highest paid: %s (%.2f)", WatchLabel(app.watches[maxIndex]).c_str(), maxPrice);
        if (maxResaleIndex >= 0)
            ImGui::TextDisabled("Highest resale: %s (%.2f)", WatchLabel(app.watches[maxResaleIndex]).c_str(), maxResalePrice);
        ImGui::Separator();

        FocusPaletteSectionChild(app, "CollectionValue/Table");
        ImGui::BeginChild("##valuetable", ImVec2(-340, 0), true);
        if (rows.empty()) {
            ImGui::TextDisabled("No watches match the current filters.");
        } else {
            ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY
                | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;
            if (ImGui::BeginTable("##valuerows", 7, flags, ImVec2(0, 0))) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Watch", ImGuiTableColumnFlags_WidthStretch, 240.0f);
                ImGui::TableSetupColumn("Reference", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                ImGui::TableSetupColumn("Style", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                ImGui::TableSetupColumn("Movement", ImGuiTableColumnFlags_WidthFixed, 120.0f);
                ImGui::TableSetupColumn("Paid Price", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                ImGui::TableSetupColumn("Resale Price", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                ImGui::TableSetupColumn("Paid Share", ImGuiTableColumnFlags_WidthFixed, 80.0f);
                ImGui::TableHeadersRow();
                for (int i : rows) {
                    const Watch& w = app.watches[i];
                    ImGui::PushID(i);
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    std::string label = WatchLabel(w) + "##valuerow";
                    if (ImGui::Selectable(label.c_str(), app.selectedIndex == i, ImGuiSelectableFlags_SpanAllColumns)) {
                        app.selectedIndex = i;
                        SetStatus(app, "Selected " + label.substr(0, label.find("##valuerow")));
                    }
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(w.reference.c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(w.style.c_str());
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(w.movement.c_str());
                    ImGui::TableNextColumn();
                    char priceBuf[64];
                    snprintf(priceBuf, sizeof(priceBuf), "%.2f", w.paidPrice);
                    float rightX = ImGui::GetCursorPosX() + ImGui::GetColumnWidth() - ImGui::CalcTextSize(priceBuf).x - 8.0f;
                    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), rightX));
                    if (w.paidPrice > 0.0) ImGui::TextUnformatted(priceBuf);
                    else ImGui::TextDisabled("-");
                    ImGui::TableNextColumn();
                    snprintf(priceBuf, sizeof(priceBuf), "%.2f", w.resalePrice);
                    rightX = ImGui::GetCursorPosX() + ImGui::GetColumnWidth() - ImGui::CalcTextSize(priceBuf).x - 8.0f;
                    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), rightX));
                    if (w.resalePrice > 0.0) ImGui::TextUnformatted(priceBuf);
                    else ImGui::TextDisabled("-");
                    ImGui::TableNextColumn();
                    if (w.paidPrice > 0.0 && totalPaid > 0.0) {
                        snprintf(priceBuf, sizeof(priceBuf), "%.1f%%", 100.0 * w.paidPrice / totalPaid);
                        rightX = ImGui::GetCursorPosX() + ImGui::GetColumnWidth() - ImGui::CalcTextSize(priceBuf).x - 8.0f;
                        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), rightX));
                        ImGui::TextUnformatted(priceBuf);
                    } else {
                        ImGui::TextDisabled("-");
                    }
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();
        FocusPaletteSectionChild(app, "CollectionValue/Brands");
        ImGui::BeginChild("##valuebrands", ImVec2(0, 0), true);
        ImGui::TextUnformatted("Paid Value by Brand");
        ImGui::Separator();
        struct BrandValue { std::string name; double value = 0.0; int count = 0; };
        std::vector<BrandValue> brandValues;
        for (int i : rows) {
            const Watch& w = app.watches[i];
            std::string name = w.brand.empty() ? "(No brand)" : w.brand;
            BrandValue* bv = nullptr;
            for (auto& b : brandValues) if (b.name == name) { bv = &b; break; }
            if (!bv) { brandValues.push_back({name, 0.0, 0}); bv = &brandValues.back(); }
            bv->value += w.paidPrice;
            bv->count++;
        }
        std::sort(brandValues.begin(), brandValues.end(), [](const BrandValue& a, const BrandValue& b) {
            if (a.value != b.value) return a.value > b.value;
            return a.name < b.name;
        });
        double maxBrand = 1.0;
        for (const auto& b : brandValues) maxBrand = std::max(maxBrand, b.value);

        const ThemeDef& t = kThemes[app.activeTheme];
        ImU32 accentU32 = ImGui::ColorConvertFloat4ToU32(t.accent);
        ImU32 borderU32 = ImGui::ColorConvertFloat4ToU32(AlphaColor(t.border, 0.7f));
        ImU32 textU32 = ImGui::ColorConvertFloat4ToU32(t.text);
        if (brandValues.empty()) {
            ImGui::TextDisabled("No matching watches.");
        } else {
            for (size_t bi = 0; bi < brandValues.size(); ++bi) {
                const BrandValue& b = brandValues[bi];
                ImVec2 pos = ImGui::GetCursorScreenPos();
                float w = ImGui::GetContentRegionAvail().x;
                float labelW = 110.0f, valueW = 92.0f;
                float barArea = std::max(30.0f, w - labelW - valueW);
                float barW = barArea * (float)(b.value / maxBrand);
                ImDrawList* dl = ImGui::GetWindowDrawList();
                dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + labelW - 4, pos.y + 24), true);
                dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, b.name.c_str());
                dl->PopClipRect();
                dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barW, pos.y + 20), accentU32);
                dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
                char buf[96];
                snprintf(buf, sizeof(buf), "%.2f  (%d)", b.value, b.count);
                dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, buf);
                ImGui::PushID((int)bi);
                ImGui::InvisibleButton("##valuebrandbar", ImVec2(w, 24.0f));
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s: %.2f across %d watch(es)", b.name.c_str(), b.value, b.count);
                if (ImGui::IsItemClicked() && b.name != "(No brand)") {
                    app.valueBrandFilter = b.name;
                    SetStatus(app, "Filtered to " + b.name);
                }
                ImGui::PopID();
            }
        }
        ImGui::Spacing();
        ImGui::TextUnformatted("Paid Value by Style");
        ImGui::Separator();
        struct StyleValue { std::string name; double value = 0.0; int count = 0; };
        std::vector<StyleValue> styleValues;
        for (int i : rows) {
            const Watch& w = app.watches[i];
            std::string name = w.style.empty() ? "(Unspecified)" : w.style;
            StyleValue* sv = nullptr;
            for (auto& s : styleValues) if (s.name == name) { sv = &s; break; }
            if (!sv) { styleValues.push_back({name, 0.0, 0}); sv = &styleValues.back(); }
            sv->value += w.paidPrice;
            sv->count++;
        }
        std::sort(styleValues.begin(), styleValues.end(), [](const StyleValue& a, const StyleValue& b) {
            if (a.value != b.value) return a.value > b.value;
            return a.name < b.name;
        });
        double maxStyle = 1.0;
        for (const auto& s : styleValues) maxStyle = std::max(maxStyle, s.value);
        if (styleValues.empty()) {
            ImGui::TextDisabled("No matching watches.");
        } else {
            for (size_t si = 0; si < styleValues.size(); ++si) {
                const StyleValue& s = styleValues[si];
                ImVec2 pos = ImGui::GetCursorScreenPos();
                float w = ImGui::GetContentRegionAvail().x;
                float labelW = 110.0f, valueW = 92.0f;
                float barArea = std::max(30.0f, w - labelW - valueW);
                float barW = barArea * (float)(s.value / maxStyle);
                ImDrawList* dl = ImGui::GetWindowDrawList();
                dl->PushClipRect(ImVec2(pos.x, pos.y), ImVec2(pos.x + labelW - 4, pos.y + 24), true);
                dl->AddText(ImVec2(pos.x, pos.y + 3), textU32, s.name.c_str());
                dl->PopClipRect();
                dl->AddRectFilled(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barW, pos.y + 20), accentU32);
                dl->AddRect(ImVec2(pos.x + labelW, pos.y + 2), ImVec2(pos.x + labelW + barArea, pos.y + 20), borderU32);
                char buf[96];
                snprintf(buf, sizeof(buf), "%.2f  (%d)", s.value, s.count);
                dl->AddText(ImVec2(pos.x + labelW + barArea + 6, pos.y + 3), textU32, buf);
                ImGui::PushID((int)si + 100);
                ImGui::InvisibleButton("##valuestylebar", ImVec2(w, 24.0f));
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s: %.2f across %d watch(es)", s.name.c_str(), s.value, s.count);
                if (ImGui::IsItemClicked() && s.name != "(Unspecified)") {
                    app.valueStyleFilter = s.name;
                    SetStatus(app, "Filtered to " + s.name);
                }
                ImGui::PopID();
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

static void DrawStatusBar(AppState& app) {
    if (app.statusTime <= 0.0f || app.statusMessage.empty()) return;
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - 28));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, 28));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDocking;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 4));
    if (ImGui::Begin("##statusbar", nullptr, flags)) {
        ImGui::TextUnformatted(app.statusMessage.c_str());
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

int main() {
    if (!glfwInit())
        return 1;

#ifdef __APPLE__
    // macOS only exposes modern OpenGL contexts as forward-compatible core profiles.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif
    GLFWwindow* window = glfwCreateWindow(1280, 800, "WatchTome - Watch Collection", nullptr, nullptr);
    if (window == nullptr) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    AppState app;
    app.exeDir = GetExeDir();
    app.dataDir = app.exeDir / "data";
    app.imagesDir = app.dataDir / "images";
    app.dbPath = app.dataDir / "collection.db";
    app.themesPath = app.dataDir / "themes.cfg";
    app.iniPath = app.dataDir / "layout.ini";
    app.iniPathStr = app.iniPath.string();
    {
        std::error_code ec;
        fs::create_directories(app.imagesDir, ec);
    }
    LoadCommandPaletteConfig(app.dataDir);
    LoadThemes(app);
    LoadCollection(app);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = app.iniPathStr.c_str();

    ImGui::LoadIniSettingsFromDisk(io.IniFilename);

    ApplyTheme(kThemes[app.activeTheme]);

    ImGui_ImplGlfw_InitForOpenGL(window, true);
#ifdef __APPLE__
    ImGui_ImplOpenGL3_Init("#version 150");
#else
    ImGui_ImplOpenGL3_Init("#version 130");
#endif

    int startupFocusFrames = 5;

    bool requestQuit = false;
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window) && !requestQuit) {
        glfwPollEvents();

        double now = glfwGetTime();
        float dt = (float)(now - lastTime);
        lastTime = now;
        if (app.statusTime > 0.0f) { app.statusTime -= dt; if (app.statusTime < 0.0f) app.statusTime = 0.0f; }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Global hotkeys
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Q, false)) {
            requestQuit = true;
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Slash, false)) {
            app.showCommandPalette = true;
            app.commandSelection = 0;
            app.commandResultsSelected = false;
            app.commandResultsFocusPending = false;
            app.commandQuery[0] = '\0';
        }
        if (!io.WantTextInput && !io.KeyCtrl && !io.KeyAlt && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Slash, false)) {
            app.showKeybindings = !app.showKeybindings;
            if (app.showKeybindings) RequestFocus(app, "Keybindings");
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S)) {
            SaveCollection(app);
            SetStatus(app, "Collection saved.");
        }

        // Dockspace over main viewport
        ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

        DrawCollectionWindow(app);
        DrawAddWatchWindow(app);
        DrawCalibreDatabaseWindow(app);
        DrawCalibreFormWindow(app);
        DrawJournalWindow(app);
        DrawWatchDatabaseWindow(app);
        DrawCollectionTrendsWindow(app);
        DrawCollectionValueWindow(app);
        DrawMarketTrendsWindow(app);
        DrawMovementHealthWindow(app);
        DrawTimeSetterWindow(app);
        DrawCalibrePickerWindow(app);
        DrawFileDialog(app);
        DrawCommandPalette(app, requestQuit);
        DrawKeybindingsWindow(app);
        DrawThemesWindow(app);
        DrawStatusBar(app);

        if (startupFocusFrames > 0) {
            if (app.showCollection && !app.showAddWatch) ImGui::SetWindowFocus("Collection");
            startupFocusFrames--;
        }

        // A small hint window when collection is hidden and no other windows? keep minimal.
        if (!app.showCollection && !app.showAddWatch) {
            ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
            ImGui::Begin("##hint", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
            ImGui::TextDisabled("Ctrl+/ for command palette");
            ImGui::End();
        }

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.05f, 0.05f, 0.05f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    SaveCollection(app);
    ImGui::SaveIniSettingsToDisk(io.IniFilename);
    FreeWatchImagePreview(app);
    for (auto& w : app.watches) FreeTexture(w);
    for (auto& c : app.calibres) FreeTexture(c);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
