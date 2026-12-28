#ifndef MAIN_HPP
#define MAIN_HPP

#include <GL/gl.h>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_stdlib.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct Watch {
    std::string id;
    std::string brand;
    std::string model;
    std::string reference;
    double paidPrice = 0.0;
    std::string style;
    std::string movement;
    std::string caliber;
    std::string battery;
    std::string caseSize;
    std::string caseHeight;
    std::string lugToLug;
    std::string lugWidth;
    std::string crystal;
    std::string waterResistance;
    std::string serviceDate;
    std::string batteryDate;
    std::string notes;
    std::string imagePath; // stored relative to data dir
    unsigned int texture = 0;
    int imageWidth = 0;
    int imageHeight = 0;
};

struct JournalEntry {
    std::string date; // YYYY-MM-DD
    std::vector<std::string> watchIds;
    std::string notes;
};

struct MovementReading {
    std::string id;
    std::string watchId;
    std::string date; // YYYY-MM-DD
    double accuracy = 0.0;   // seconds per day
    double beatError = 0.0;  // milliseconds
    double amplitude = 0.0;  // degrees
};

struct PriceEntry {
    std::string id;
    std::string watchId;
    std::string date; // YYYY-MM-DD
    double price = 0.0;
    std::string source;
};

struct AppState {
    fs::path exeDir;
    fs::path dataDir;
    fs::path imagesDir;
    fs::path dbPath;
    fs::path iniPath;
    std::string iniPathStr;

    std::vector<Watch> watches;
    std::vector<JournalEntry> journal;
    std::vector<MovementReading> readings;
    std::vector<PriceEntry> priceEntries;
    int selectedIndex = -1;

    bool showCollection = true;
    bool showAddWatch = false;
    bool showCommandPalette = false;
    bool showKeybindings = false;
    bool showJournal = false;
    bool showMovementHealth = false;
    bool showMovementReadingForm = false;
    bool showWatchDatabase = false;
    bool showCollectionTrends = false;
    bool showCollectionValue = false;
    bool showMarketTrends = false;
    bool showMarketPriceForm = false;
    bool showThemes = false;
    bool requestDeleteConfirm = false;

    // add/edit form
    bool editing = false;
    int editingIndex = -1;
    char fBrand[128] = {};
    char fModel[128] = {};
    char fReference[128] = {};
    char fPaidPrice[32] = {};
    char fStyle[128] = {};
    char fMovementType[64] = {};
    char fCaliber[128] = {};
    char fBattery[128] = {};
    char fCaseSize[64] = {};
    char fCaseHeight[64] = {};
    char fLugToLug[64] = {};
    char fLugWidth[64] = {};
    char fCrystal[128] = {};
    char fWaterResistance[64] = {};
    char fServiceDate[32] = {};
    char fBatteryDate[32] = {};
    char fNotes[1024] = {};
    std::string fImagePath; // absolute path picked
    char fImagePathBuf[1024] = {};
    std::string fExistingImage; // existing relative path when editing
    std::string statusMessage;
    float statusTime = 0.0f;

    // command palette
    char commandQuery[128] = {};
    int commandSelection = 0;

    // file dialog
    bool showFileDialog = false;
    fs::path fileDialogDir;
    std::string fileDialogSelected;
    char fileDialogPathBuf[1024] = {};
    std::vector<fs::directory_entry> fileDialogEntries;
    int fileDialogSelection = 0;
    bool fileDialogShowAll = false;

    // journal
    int journalYear = 0;
    int journalMonth = 0; // 1-12
    int journalSelectedDay = 0;
    int journalWornSelection = 0;
    char journalNotes[2048] = {};

    // themes
    int activeTheme = 0;
    int themeBeforeDialog = 0;
    int themeSelection = 0;
    int themesIgnoreEnterFrames = 0;

    // watch database
    char databaseFilter[128] = {};

    // trends
    int trendView = 0; // 0=most worn, 1=case size, 2=style
    int trendYear = 0; // 0=current
    std::string trendStyleFilter;

    // collection value report
    char valueFilter[128] = {};
    std::string valueBrandFilter;
    std::string valueStyleFilter;
    int valueMovementFilter = 0;
    bool valueOnlyPriced = false;
    int valueSort = 0;

    // market trends
    std::string marketWatchId;
    std::string marketSelectedPriceId;
    std::string marketFormWatchId;
    int marketYearFrom = 0; // 0=current year
    int marketYearTo = 0;   // 0=current year
    bool editingPriceEntry = false;
    int editingPriceEntryIndex = -1;
    char fPriceDate[32] = {};
    char fPriceValue[64] = {};
    char fPriceSource[128] = {};

    // movement health
    std::string movementWatchId;
    std::string movementSelectedReadingId;
    std::string movementFormWatchId;
    std::string palettePayload;
    bool editingReading = false;
    int editingReadingIndex = -1;
    char fReadingDate[32] = {};
    char fReadingAccuracy[32] = {};
    char fReadingBeatError[32] = {};
    char fReadingAmplitude[32] = {};

    // keyboard focus helpers
    std::string focusWindow; // title ID to focus on next frame
    std::string focusedPanel; // current panel context for command palette
    bool fileDialogFocusPath = false;
    bool fileDialogFocusList = false;
    bool journalFocusNotes = false;
    bool journalFocusWorn = false;
    bool formFocusBrand = false;
};

#endif
