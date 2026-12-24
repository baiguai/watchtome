#include "main.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#else
#include <unistd.h>
#endif

static std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    return s.substr(a, b - a + 1);
}

static std::string MakeId() {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    return std::to_string((long long)now);
}

static fs::path GetExeDir() {
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
    if (n > 0) return fs::path(std::string(buf, n)).parent_path();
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

static const std::string kBase64Chars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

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

static std::vector<unsigned char> ReadFileBytes(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return {};
    return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

static bool WriteFileBytes(const fs::path& p, const std::vector<unsigned char>& data) {
    std::ofstream f(p, std::ios::binary);
    if (!f) return false;
    if (!data.empty()) f.write((const char*)data.data(), (std::streamsize)data.size());
    return (bool)f;
}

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

static void FreeTexture(Watch& w) {
    if (w.texture) {
        GLuint t = (GLuint)w.texture;
        glDeleteTextures(1, &t);
        w.texture = 0;
    }
}

static void LoadWatchTexture(Watch& w, const fs::path& dataDir) {
    FreeTexture(w);
    w.imageWidth = 0; w.imageHeight = 0;
    if (w.imagePath.empty()) return;
    fs::path p = dataDir / w.imagePath;
    std::vector<unsigned char> bytes = ReadFileBytes(p);
    if (bytes.empty()) return;
    w.texture = CreateTextureFromMemory(bytes.data(), (int)bytes.size(), w.imageWidth, w.imageHeight);
}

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

static void SetStatus(AppState& app, const std::string& msg) {
    app.statusMessage = msg;
    app.statusTime = 4.0f;
}

static void RequestFocus(AppState& app, const char* windowId) {
    app.focusWindow = windowId;
}

static void ApplyPendingFocus(AppState& app, const char* windowId) {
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
        f << "movement=" << EscapeField(w.movement) << "\n";
        f << "caseSize=" << EscapeField(w.caseSize) << "\n";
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
    f << "UISTATE\n";
    f << "collection=" << (app.showCollection ? 1 : 0) << "\n";
    f << "journal=" << (app.showJournal ? 1 : 0) << "\n";
    f << "keybindings=" << (app.showKeybindings ? 1 : 0) << "\n";
    f << "ENDUISTATE\n";
}

static void LoadCollection(AppState& app) {
    for (auto& w : app.watches) FreeTexture(w);
    app.watches.clear();
    app.journal.clear();
    std::ifstream f(app.dbPath, std::ios::binary);
    if (!f) return;
    std::string line;
    Watch cur;
    JournalEntry je;
    bool inWatch = false;
    bool inJournal = false;
    bool inUiState = false;
    std::string imageDataB64;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line == "WATCH") { cur = Watch(); inWatch = true; inJournal = false; imageDataB64.clear(); continue; }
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
                app.watches.push_back(cur);
            }
            inWatch = false;
            continue;
        }
        if (line == "UISTATE") { inUiState = true; inWatch = false; inJournal = false; continue; }
        if (line == "ENDUISTATE") { inUiState = false; continue; }
        if (line == "JOURNAL") { je = JournalEntry(); inJournal = true; inWatch = false; continue; }
        if (line == "ENDJOURNAL") {
            if (inJournal && !je.date.empty()) app.journal.push_back(je);
            inJournal = false;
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
            else if (key == "movement") cur.movement = val;
            else if (key == "caseSize") cur.caseSize = val;
            else if (key == "serviceDate") cur.serviceDate = val;
            else if (key == "batteryDate") cur.batteryDate = val;
            else if (key == "notes") cur.notes = val;
            else if (key == "image") cur.imagePath = val;
            else if (key == "imageData") imageDataB64 = line.substr(eq + 1); // raw base64, no unescape
        } else if (inJournal) {
            if (key == "date") je.date = val;
            else if (key == "watch") je.watchIds.push_back(val);
            else if (key == "notes") je.notes = val;
        } else if (inUiState) {
            bool on = (val == "1");
            if (key == "collection") app.showCollection = on;
            else if (key == "journal") app.showJournal = on;
            else if (key == "keybindings") app.showKeybindings = on;
        }
    }
    for (auto& w : app.watches) LoadWatchTexture(w, app.dataDir);
}

static std::string ToLower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

static bool ContainsCI(const std::string& hay, const std::string& needle) {
    if (needle.empty()) return true;
    return ToLower(hay).find(ToLower(needle)) != std::string::npos;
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

static void OpenFileDialog(AppState& app) {
    app.showFileDialog = true;
    app.fileDialogFocusList = true;
    RequestFocus(app, "Select Image##filedialog");
    if (!app.fImagePathBuf[0]) {
        // default to home or cwd
        const char* home = getenv("HOME");
#ifdef _WIN32
        if (!home) home = getenv("USERPROFILE");
#endif
        app.fileDialogDir = home ? fs::path(home) : fs::current_path();
    } else {
        fs::path p = fs::path(app.fImagePathBuf);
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

static void ClearForm(AppState& app) {
    memset(app.fBrand, 0, sizeof(app.fBrand));
    memset(app.fModel, 0, sizeof(app.fModel));
    memset(app.fReference, 0, sizeof(app.fReference));
    memset(app.fMovement, 0, sizeof(app.fMovement));
    memset(app.fCaseSize, 0, sizeof(app.fCaseSize));
    memset(app.fServiceDate, 0, sizeof(app.fServiceDate));
    memset(app.fBatteryDate, 0, sizeof(app.fBatteryDate));
    memset(app.fNotes, 0, sizeof(app.fNotes));
    memset(app.fImagePathBuf, 0, sizeof(app.fImagePathBuf));
    app.fImagePath.clear();
    app.fExistingImage.clear();
    app.editing = false;
    app.editingIndex = -1;
}

static void OpenAddWatch(AppState& app) {
    ClearForm(app);
    app.showAddWatch = true;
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
    snprintf(app.fBrand, sizeof(app.fBrand), "%s", w.brand.c_str());
    snprintf(app.fModel, sizeof(app.fModel), "%s", w.model.c_str());
    snprintf(app.fReference, sizeof(app.fReference), "%s", w.reference.c_str());
    snprintf(app.fMovement, sizeof(app.fMovement), "%s", w.movement.c_str());
    snprintf(app.fCaseSize, sizeof(app.fCaseSize), "%s", w.caseSize.c_str());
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
    w.movement = Trim(app.fMovement);
    w.caseSize = Trim(app.fCaseSize);
    w.serviceDate = Trim(app.fServiceDate);
    w.batteryDate = Trim(app.fBatteryDate);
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
    FreeTexture(app.watches[idx]);
    app.watches.erase(app.watches.begin() + idx);
    if (app.selectedIndex >= (int)app.watches.size()) app.selectedIndex = (int)app.watches.size() - 1;
    SaveCollection(app);
    SetStatus(app, "Watch deleted.");
}

static void ApplyGrayscaleTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 4.0f;
    style.FrameRounding = 2.0f;
    style.GrabRounding = 2.0f;
    style.ScrollbarRounding = 2.0f;
    style.TabRounding = 2.0f;
    style.FrameBorderSize = 1.0f;
    style.WindowBorderSize = 1.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text]                 = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    c[ImGuiCol_TextDisabled]         = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);
    c[ImGuiCol_WindowBg]             = ImVec4(0.08f, 0.08f, 0.08f, 1.00f);
    c[ImGuiCol_ChildBg]              = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    c[ImGuiCol_PopupBg]              = ImVec4(0.10f, 0.10f, 0.10f, 0.98f);
    c[ImGuiCol_Border]               = ImVec4(0.35f, 0.35f, 0.35f, 0.80f);
    c[ImGuiCol_BorderShadow]         = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    c[ImGuiCol_TitleBg]              = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.04f, 0.04f, 0.04f, 1.00f);
    c[ImGuiCol_MenuBarBg]            = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.05f, 0.05f, 0.05f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.70f, 0.70f, 0.70f, 1.00f);
    c[ImGuiCol_CheckMark]            = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.70f, 0.70f, 0.70f, 1.00f);
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.38f, 0.38f, 0.38f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);
    c[ImGuiCol_Separator]            = ImVec4(0.35f, 0.35f, 0.35f, 0.80f);
    c[ImGuiCol_SeparatorHovered]     = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
    c[ImGuiCol_SeparatorActive]      = ImVec4(0.80f, 0.80f, 0.80f, 1.00f);
    c[ImGuiCol_ResizeGrip]           = ImVec4(0.40f, 0.40f, 0.40f, 0.40f);
    c[ImGuiCol_ResizeGripHovered]    = ImVec4(0.70f, 0.70f, 0.70f, 0.80f);
    c[ImGuiCol_ResizeGripActive]     = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
    c[ImGuiCol_Tab]                  = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);
    c[ImGuiCol_TabHovered]           = ImVec4(0.45f, 0.45f, 0.45f, 1.00f);
    c[ImGuiCol_TabSelected]          = ImVec4(0.32f, 0.32f, 0.32f, 1.00f);
    c[ImGuiCol_TabDimmed]            = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    c[ImGuiCol_TabDimmedSelected]    = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    c[ImGuiCol_DockingPreview]       = ImVec4(0.80f, 0.80f, 0.80f, 0.40f);
    c[ImGuiCol_DockingEmptyBg]       = ImVec4(0.05f, 0.05f, 0.05f, 1.00f);
    c[ImGuiCol_TableHeaderBg]        = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    c[ImGuiCol_TableBorderStrong]    = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    c[ImGuiCol_TableBorderLight]     = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    c[ImGuiCol_TableRowBg]           = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    c[ImGuiCol_TableRowBgAlt]        = ImVec4(1.00f, 1.00f, 1.00f, 0.03f);
    c[ImGuiCol_TextSelectedBg]       = ImVec4(0.45f, 0.45f, 0.45f, 0.50f);
    // c[ImGuiCol_NavHighlight]         = ImVec4(0.80f, 0.80f, 0.80f, 1.00f);
    c[ImGuiCol_ModalWindowDimBg]     = ImVec4(0.00f, 0.00f, 0.00f, 0.65f);
}

struct CommandItem {
    const char* name;
    const char* hint;
    void (*action)(AppState&);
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

static void CmdAddWatch(AppState& app) { OpenAddWatch(app); }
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
    OpenFileDialog(app);
}
static void CmdShowCollection(AppState& app) { app.showCollection = true; RequestFocus(app, "Collection"); }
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
static void CmdShowKeybindings(AppState& app) { app.showKeybindings = true; RequestFocus(app, "Keybindings"); }
static const CommandItem kCommands[] = {
    { "Add Watch",              "Create a new watch entry",          CmdAddWatch },
    { "Edit Watch",             "Edit the selected watch",           CmdEditWatch },
    { "Delete Watch",           "Delete the selected watch",         CmdDeleteWatch },
    { "Save Watch Form",        "Submit Add/Edit Watch form",        CmdSubmitWatchForm },
    { "Browse for Image",       "Open image file picker",            CmdBrowseImage },
    { "Show Collection",        "Open the collection window",        CmdShowCollection },
    { "Show Journal",           "Open wear journal / calendar",      CmdShowJournal },
    { "Journal: Previous Month","Go back one month",                 CmdJournalPrevMonth },
    { "Journal: Next Month",    "Go forward one month",              CmdJournalNextMonth },
    { "Journal: Today",         "Jump to today",                     CmdJournalToday },
    { "Save Collection",        "Save data to disk",                 CmdSave },
    { "Keybindings",            "Show keyboard shortcuts",           CmdShowKeybindings },
};
static const int kCommandCount = (int)(sizeof(kCommands) / sizeof(kCommands[0]));

static void DrawFileDialog(AppState& app) {
    if (!app.showFileDialog) return;
    ImGui::SetNextWindowSize(ImVec2(720, 460), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Select Image##filedialog");
    if (ImGui::Begin("Select Image##filedialog", &app.showFileDialog)) {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            app.showFileDialog = false;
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
            snprintf(app.fImagePathBuf, sizeof(app.fImagePathBuf), "%s", path.c_str());
            app.fImagePath = path;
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
        }
        ImGui::EndChild();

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
    ImGui::SetNextWindowSize(ImVec2(580, 540), ImGuiCond_FirstUseEver);
    const char* title = app.editing ? "Edit Watch###AddWatch" : "Add Watch###AddWatch";
    ApplyPendingFocus(app, "AddWatch");
    if (ImGui::Begin(title, &app.showAddWatch)) {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !app.showFileDialog) {
            if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                app.showAddWatch = false;
                ClearForm(app);
            }
            if (ImGui::GetIO().KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
                SubmitWatchForm(app);
            }
            if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_B)) {
                OpenFileDialog(app);
            }
        }
        if (app.formFocusBrand) {
            ImGui::SetKeyboardFocusHere();
            app.formFocusBrand = false;
        }
        ImGui::InputText("Brand", app.fBrand, sizeof(app.fBrand));
        ImGui::InputText("Model", app.fModel, sizeof(app.fModel));
        ImGui::InputText("Reference", app.fReference, sizeof(app.fReference));
        ImGui::InputText("Movement", app.fMovement, sizeof(app.fMovement));
        ImGui::InputText("Case Size", app.fCaseSize, sizeof(app.fCaseSize));
        ImGui::InputText("Service Date", app.fServiceDate, sizeof(app.fServiceDate));
        ImGui::SameLine();
        ImGui::TextDisabled("(YYYY-MM-DD)");
        ImGui::InputText("Battery Replacement Date", app.fBatteryDate, sizeof(app.fBatteryDate));
        ImGui::SameLine();
        ImGui::TextDisabled("(YYYY-MM-DD)");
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
            OpenFileDialog(app);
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

        ImGui::Separator();
        if (ImGui::Button(app.editing ? "Save Changes" : "Add to Collection")) {
            SubmitWatchForm(app);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            app.showAddWatch = false;
            ClearForm(app);
        }
    }
    ImGui::End();

    DrawFileDialog(app);
}

static void DrawCollectionWindow(AppState& app) {
    if (!app.showCollection) return;
    ImGui::SetNextWindowSize(ImVec2(900, 600), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Collection");
    if (ImGui::Begin("Collection", &app.showCollection)) {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showCollection = false;
        }
        // Left panel: list
        ImGui::BeginChild("##list", ImVec2(280, 0), true);
        ImGui::TextUnformatted("Watches");
        ImGui::Separator();
        if (app.watches.empty()) {
            ImGui::TextDisabled("No watches yet.");
            ImGui::TextDisabled("Use Ctrl+/ for commands.");
        }

        bool listFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_RootAndChildWindows);
        bool textActive = ImGui::GetIO().WantTextInput;
        if (listFocused && !textActive && !app.watches.empty()) {
            if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) {
                app.selectedIndex = std::min(app.selectedIndex + 1, (int)app.watches.size() - 1);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) {
                app.selectedIndex = std::max(app.selectedIndex - 1, 0);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G) && !ImGui::GetIO().KeyShift) {
                app.selectedIndex = 0;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_G) && ImGui::GetIO().KeyShift) {
                app.selectedIndex = (int)app.watches.size() - 1;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_E) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
                OpenEditWatch(app, app.selectedIndex);
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Delete) || (ImGui::IsKeyPressed(ImGuiKey_X))) {
                if (app.selectedIndex >= 0) app.requestDeleteConfirm = true;
            }
        }

        for (int i = 0; i < (int)app.watches.size(); ++i) {
            const Watch& w = app.watches[i];
            std::string label = w.brand;
            if (!w.model.empty()) { if (!label.empty()) label += " "; label += w.model; }
            if (label.empty()) label = "(untitled)";
            label += "##" + w.id;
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

        ImGui::SameLine();

        // Right panel: details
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
                if (ImGui::Button("Cancel", ImVec2(120, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::Separator();
            if (!w.reference.empty()) { ImGui::Text("Reference:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.reference.c_str()); }
            if (!w.movement.empty())  { ImGui::Text("Movement:");  ImGui::SameLine(); ImGui::TextWrapped("%s", w.movement.c_str()); }
            if (!w.caseSize.empty())  { ImGui::Text("Case Size:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.caseSize.c_str()); }
            if (!w.serviceDate.empty()) { ImGui::Text("Service Date:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.serviceDate.c_str()); }
            if (!w.batteryDate.empty()) { ImGui::Text("Battery Replaced:"); ImGui::SameLine(); ImGui::TextWrapped("%s", w.batteryDate.c_str()); }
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
}

static void DrawCommandPalette(AppState& app, bool& requestQuit) {
    if (!app.showCommandPalette) return;

    ImGui::OpenPopup("Command Palette");
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.35f));
    ImGui::SetNextWindowSize(ImVec2(520, 0));

    if (ImGui::BeginPopupModal("Command Palette", &app.showCommandPalette, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
        // Handle Escape key to close the palette
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            app.showCommandPalette = false;
        }
        bool submitted = ImGui::InputText("##cmd", app.commandQuery, sizeof(app.commandQuery),
            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere(-1);

        // build filtered list
        std::vector<int> matches;
        for (int i = 0; i < kCommandCount; ++i) {
            if (ContainsCI(kCommands[i].name, app.commandQuery) || ContainsCI(kCommands[i].hint, app.commandQuery))
                matches.push_back(i);
        }
        // extra command: quit
        bool showQuit = ContainsCI("Quit", app.commandQuery) || ContainsCI("Exit application", app.commandQuery);

        if (app.commandSelection >= (int)matches.size() + (showQuit ? 1 : 0)) app.commandSelection = 0;
        if (app.commandSelection < 0) app.commandSelection = 0;

        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow) || (ImGui::IsKeyPressed(ImGuiKey_N) && ImGui::GetIO().KeyCtrl)
            || (ImGui::IsKeyPressed(ImGuiKey_J) && !ImGui::GetIO().WantTextInput)) app.commandSelection++;
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) || (ImGui::IsKeyPressed(ImGuiKey_P) && ImGui::GetIO().KeyCtrl)
            || (ImGui::IsKeyPressed(ImGuiKey_K) && !ImGui::GetIO().WantTextInput)) app.commandSelection--;
        int total = (int)matches.size() + (showQuit ? 1 : 0);
        if (total > 0) {
            if (app.commandSelection < 0) app.commandSelection = total - 1;
            if (app.commandSelection >= total) app.commandSelection = 0;
        }

        ImGui::Separator();
        ImGui::BeginChild("##cmdlist", ImVec2(0, 220), false);
        int idxShown = 0;
        for (int mi = 0; mi < (int)matches.size(); ++mi) {
            int ci = matches[mi];
            bool selected = (idxShown == app.commandSelection);
            std::string label = std::string(kCommands[ci].name) + "##cmd" + std::to_string(ci);
            if (ImGui::Selectable(label.c_str(), selected)) {
                kCommands[ci].action(app);
                app.showCommandPalette = false;
                app.commandQuery[0] = '\0';
                app.commandSelection = 0;
                ImGui::CloseCurrentPopup();
            }
            if (selected) ImGui::SetItemDefaultFocus();
            ImGui::SameLine(260);
            ImGui::TextDisabled("%s", kCommands[ci].hint);
            idxShown++;
        }
        if (showQuit) {
            bool selected = (idxShown == app.commandSelection);
            if (ImGui::Selectable("Quit##cmdquit", selected)) {
                requestQuit = true;
                app.showCommandPalette = false;
                ImGui::CloseCurrentPopup();
            }
            if (selected) ImGui::SetItemDefaultFocus();
            ImGui::SameLine(260);
            ImGui::TextDisabled("Exit the application");
            idxShown++;
        }
        if (idxShown == 0) {
            ImGui::TextDisabled("No matching commands.");
        }
        ImGui::EndChild();

        if (submitted && total > 0) {
            // execute selected
            if (app.commandSelection < (int)matches.size()) {
                kCommands[matches[app.commandSelection]].action(app);
            } else {
                requestQuit = true;
            }
            app.showCommandPalette = false;
            app.commandQuery[0] = '\0';
            app.commandSelection = 0;
            ImGui::CloseCurrentPopup();
        }

        ImGui::TextDisabled("Up/Down to navigate, Enter to run, Esc to close");
        ImGui::EndPopup();
    } else {
        // popup closed externally
        app.commandQuery[0] = '\0';
        app.commandSelection = 0;
    }
}

static void DrawKeybindingsWindow(AppState& app) {
    if (!app.showKeybindings) return;
    ImGui::SetNextWindowSize(ImVec2(520, 360), ImGuiCond_FirstUseEver);
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ApplyPendingFocus(app, "Keybindings");
    if (ImGui::Begin("Keybindings", &app.showKeybindings)) {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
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
        ImGui::BulletText("Ctrl+Enter    : Save watch");
        ImGui::BulletText("Esc           : Cancel");
        ImGui::Spacing();

        ImGui::TextUnformatted("Journal");
        ImGui::Separator();
        ImGui::BulletText("h/l or Left/Right : Previous / next day");
        ImGui::BulletText("j/k or Down/Up    : Previous / next week");
        ImGui::BulletText("g / G        : First / last day of month");
        ImGui::BulletText("[ / ]        : Previous / next month");
        ImGui::BulletText("t            : Jump to today");
        ImGui::BulletText("Enter        : Focus worn watches list");
        ImGui::BulletText("j/k, Space   : Navigate / toggle worn watch");
        ImGui::BulletText("n            : Focus notes");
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
    ImGui::SetNextWindowSize(ImVec2(980, 640), ImGuiCond_FirstUseEver);
    ApplyPendingFocus(app, "Journal");
    if (ImGui::Begin("Journal", &app.showJournal)) {
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::GetIO().WantTextInput) {
            app.showJournal = false;
        }
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput) {
            bool ctrl = ImGui::GetIO().KeyCtrl;
            if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket) || (ctrl && ImGui::IsKeyPressed(ImGuiKey_LeftArrow))) ShiftJournalMonth(app, -1);
            if (ImGui::IsKeyPressed(ImGuiKey_RightBracket) || (ctrl && ImGui::IsKeyPressed(ImGuiKey_RightArrow))) ShiftJournalMonth(app, 1);
            if (ImGui::IsKeyPressed(ImGuiKey_T)) GoJournalToday(app);
            if (ImGui::IsKeyPressed(ImGuiKey_N)) app.journalFocusNotes = true;
            if (ImGui::IsKeyPressed(ImGuiKey_Enter)) app.journalFocusWorn = true;
            bool calFocused = !app.journalFocusWorn && !app.journalFocusNotes;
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

        // Month navigation
        if (ImGui::Button("<##prevMonth")) ShiftJournalMonth(app, -1);
        ImGui::SameLine();
        ImGui::Text("%s %d", MonthName(app.journalMonth), app.journalYear);
        ImGui::SameLine();
        if (ImGui::Button(">##nextMonth")) ShiftJournalMonth(app, 1);
        ImGui::SameLine();
        if (ImGui::Button("Today")) GoJournalToday(app);

        ImGui::Separator();

        // Layout: calendar left, day details right
        ImGui::BeginChild("##calpane", ImVec2(560, 0), true);
        static const char* dow[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
        if (ImGui::BeginTable("##calendar", 7, ImGuiTableFlags_BordersInner)) {
            for (int i = 0; i < 7; ++i)
                ImGui::TableSetupColumn(dow[i]);
            ImGui::TableHeadersRow();
            int firstDow = DayOfWeek(app.journalYear, app.journalMonth, 1); // 0=Sun
            int dim = DaysInMonth(app.journalYear, app.journalMonth);
            int cell = 0;
            for (int i = 0; i < firstDow; ++i) {
                ImGui::TableNextColumn();
                ImGui::Dummy(ImVec2(0, 52));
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
                    float thumb = 18.0f;
                    int shown = 0;
                    for (auto& wid : je->watchIds) {
                        if (shown >= 2) break;
                        Watch* w = FindWatch(app, wid);
                        if (w && w->texture) {
                            ImGui::Image((ImTextureID)(intptr_t)w->texture, ImVec2(thumb, thumb));
                            ImGui::SameLine();
                            shown++;
                        }
                    }
                    if (shown == 0) ImGui::TextDisabled("%zu worn", je->watchIds.size());
                    else if ((int)je->watchIds.size() > shown) ImGui::TextDisabled("+%zu", je->watchIds.size() - shown);
                    else ImGui::NewLine();
                } else {
                    ImGui::Dummy(ImVec2(1, 18));
                }
                ImGui::PopID();
                cell++;
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // Day detail
        ImGui::BeginChild("##daydetail", ImVec2(0, 0), true);
        std::string selectedDate = DateKey(app.journalYear, app.journalMonth, app.journalSelectedDay);
        ImGui::Text("Date: %s", selectedDate.c_str());
        ImGui::Separator();

        JournalEntry& entry = GetOrCreateJournalEntry(app, selectedDate);
        ImGui::Text("Worn watches:");
        if (app.watches.empty()) {
            ImGui::TextDisabled("No watches in collection.");
        } else {
            if (app.journalFocusWorn) { ImGui::SetNextWindowFocus(); app.journalFocusWorn = false; }
            ImGui::BeginChild("##wornlist", ImVec2(0, 180), true);
            bool wornFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput;
            if (wornFocused) {
                if (ImGui::IsKeyPressed(ImGuiKey_J) || ImGui::IsKeyPressed(ImGuiKey_DownArrow))
                    app.journalWornSelection = std::min(app.journalWornSelection + 1, (int)app.watches.size() - 1);
                if (ImGui::IsKeyPressed(ImGuiKey_K) || ImGui::IsKeyPressed(ImGuiKey_UpArrow))
                    app.journalWornSelection = std::max(app.journalWornSelection - 1, 0);
                if (ImGui::IsKeyPressed(ImGuiKey_Space) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
                    if (app.journalWornSelection >= 0 && app.journalWornSelection < (int)app.watches.size())
                        ToggleJournalWatch(app, entry, app.watches[app.journalWornSelection].id);
                }
            }
            for (int i = 0; i < (int)app.watches.size(); ++i) {
                auto& w = app.watches[i];
                bool worn = std::find(entry.watchIds.begin(), entry.watchIds.end(), w.id) != entry.watchIds.end();
                std::string label = w.brand;
                if (!w.model.empty()) { if (!label.empty()) label += " "; label += w.model; }
                if (label.empty()) label = "(untitled)";
                label += "##jw" + w.id;
                if (ImGui::Checkbox(label.c_str(), &worn)) {
                    app.journalWornSelection = i;
                    ToggleJournalWatch(app, entry, w.id);
                }
                if (wornFocused && app.journalWornSelection == i) ImGui::SetScrollHereY(0.5f);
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

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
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
    app.iniPath = app.dataDir / "layout.ini";
    app.iniPathStr = app.iniPath.string();
    {
        std::error_code ec;
        fs::create_directories(app.imagesDir, ec);
    }
    LoadCollection(app);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = app.iniPathStr.c_str();

    ImGui::LoadIniSettingsFromDisk(io.IniFilename);

    ApplyGrayscaleTheme();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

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
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Slash, false)) {
            app.showCommandPalette = true;
            app.commandSelection = 0;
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
        DrawJournalWindow(app);
        DrawCommandPalette(app, requestQuit);
        DrawKeybindingsWindow(app);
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
    for (auto& w : app.watches) FreeTexture(w);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
