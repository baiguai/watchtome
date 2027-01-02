#ifndef MAIN_HPP
#define MAIN_HPP

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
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

/*!
    Watch Struct
*/
//>>
struct Watch {
    std::string id;
    std::string brand;
    std::string model;
    std::string reference;
    double paidPrice = 0.0;
    bool wishlist = false;
    std::string purchaseDate;
    double resalePrice = 0.0;
    std::string style;
    std::string movement;
    std::string caliber;
    std::string caliberId; // optional link to Calibre::id; empty = ad-hoc caliber text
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
//<<
//!

/*!
    Journal Entry Struct
*/
//>>
struct JournalEntry {
    std::string date; // YYYY-MM-DD
    std::vector<std::string> watchIds;
    std::string notes;
};
//<<
//!

/*!
    Movement Reading Struct
*/
//>>
struct MovementReading {
    std::string id;
    std::string watchId;
    std::string date; // YYYY-MM-DD
    double accuracy = 0.0;   // seconds per day
    double beatError = 0.0;  // milliseconds
    double amplitude = 0.0;  // degrees
};
//<<
//!

/*!
    Price Entry Struct
*/
//>>
struct PriceEntry {
    std::string id;
    std::string watchId;
    std::string date; // YYYY-MM-DD
    double price = 0.0;
    std::string source;
};
//<<
//!

/*!
    Calibre Struct
*/
//>>
struct Calibre {
    std::string id;
    std::string name;          // caliber designation, e.g. "NH35A", "Cal. 3135", "ETA 2824-2"
    std::string manufacturer;  // movement maker, e.g. Seiko, Rolex, ETA
    std::string movementType;  // matches kMovementTypes where applicable
    std::string aliases;       // base calibre, equivalent models
    std::string origin;        // country of origin / manufacture
    std::string productionYears;
    std::string diameter;
    std::string height;
    std::string jewels;
    std::string frequency;     // beat rate / quartz frequency
    std::string accuracy;      // rated tolerance
    std::string liftAngle;     // timegrapher lift angle
    std::string powerReserve;  // power reserve or battery life
    std::string winding;       // winding / drive mechanism
    std::string escapement;    // escapement / regulation
    std::string complications;
    std::string features;
    std::string battery;       // cell code for quartz/solar
    std::string serviceInterval;
    std::string extraSpecs;    // free-form additional specs
    std::string notes;
    std::string imagePath; // stored relative to data dir
    unsigned int texture = 0;
    int imageWidth = 0;
    int imageHeight = 0;
};
//<<
//!

/*!
    App State Struct
*/
//>>
struct AppState {
    fs::path exeDir;
    fs::path dataDir;
    fs::path imagesDir;
    fs::path dbPath;
    fs::path themesPath;
    fs::path iniPath;
    std::string iniPathStr;

    std::vector<Watch> watches;
    std::vector<Calibre> calibres;
    std::vector<JournalEntry> journal;
    std::vector<MovementReading> readings;
    std::vector<PriceEntry> priceEntries;
    int selectedIndex = -1;
    float collectionWatchesWidth = 280.0f;
    char collectionFilter[128] = {};
    bool collectionFocusFilter = false;
    bool collectionShowWishlist = false;

    bool showCollection = true;
    bool showAddWatch = false;
    bool showCommandPalette = false;
    bool showKeybindings = false;
    bool showJournal = false;
    bool showMovementHealth = false;
    bool showMovementReadingForm = false;
    bool showWatchDatabase = false;
    bool showCalibreDatabase = false;
    bool showCalibreForm = false;
    bool showCalibrePicker = false;
    bool calibreRequestDeleteConfirm = false;
    bool showCollectionTrends = false;
    bool showCollectionValue = false;
    bool showMarketTrends = false;
    bool showMarketPriceForm = false;
    bool showTimeSetter = false;
    bool timeSetterFrozen = false;
    int64_t timeSetterFrozenAt = 0;
    bool showThemes = false;
    bool requestDeleteConfirm = false;

    // add/edit form
    bool editing = false;
    int editingIndex = -1;
    char fBrand[128] = {};
    char fModel[128] = {};
    char fReference[128] = {};
    char fPaidPrice[32] = {};
    bool fWishlist = false;
    char fPurchaseDate[32] = {};
    char fResalePrice[32] = {};
    char fStyle[128] = {};
    char fMovementType[64] = {};
    char fCaliber[128] = {};
    std::string fCaliberId; // linked calibre id when picked from Calibre Database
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
    std::string fImagePath; // path picked for the current form
    char fImagePathBuf[1024] = {};
    std::string fExistingImage; // existing relative path when editing
    unsigned int fImagePreviewTexture = 0;
    int fImagePreviewWidth = 0;
    int fImagePreviewHeight = 0;
    std::string fImagePreviewSource;
    bool fImagePreviewFailed = false;
    std::string statusMessage;
    float statusTime = 0.0f;

    // command palette
    char commandQuery[128] = {};
    int commandSelection = 0;
    bool commandResultsSelected = false;
    bool commandResultsFocusPending = false;
    std::string commandFocusSection;

    // file dialog
    bool showFileDialog = false;
    fs::path fileDialogDir;
    std::string fileDialogSelected;
    char fileDialogPathBuf[1024] = {};
    std::vector<fs::directory_entry> fileDialogEntries;
    int fileDialogSelection = 0;
    bool fileDialogShowAll = false;
    int fileDialogTarget = 0; // 0 = watch image, 1 = calibre image

    // calibre database & form
    std::string selectedCalibreId;
    char calibreFilter[128] = {};
    int calibreTypeFilter = 0; // 0 = all, otherwise index into kMovementTypes + 1
    char calibrePickerFilter[128] = {};
    int calibrePickerSelection = 0;
    bool calibreFormFromPicker = false;
    bool editingCalibre = false;
    int editingCalibreIndex = -1;
    std::string fCalEditingId; // stable id of calibre being edited
    char fCalName[128] = {};
    char fCalManufacturer[128] = {};
    char fCalMovementType[64] = {};
    char fCalAliases[256] = {};
    char fCalOrigin[128] = {};
    char fCalProductionYears[128] = {};
    char fCalDiameter[64] = {};
    char fCalHeight[64] = {};
    char fCalJewels[64] = {};
    char fCalFrequency[128] = {};
    char fCalAccuracy[128] = {};
    char fCalLiftAngle[64] = {};
    char fCalPowerReserve[128] = {};
    char fCalWinding[256] = {};
    char fCalEscapement[256] = {};
    char fCalComplications[512] = {};
    char fCalFeatures[1024] = {};
    char fCalBattery[128] = {};
    char fCalServiceInterval[128] = {};
    char fCalExtraSpecs[2048] = {};
    char fCalNotes[2048] = {};
    std::string fCalImagePath; // absolute path picked
    char fCalImagePathBuf[1024] = {};
    std::string fCalExistingImage; // existing relative path when editing
    bool fCalImageCleared = false;

    // journal
    int journalYear = 0;
    int journalMonth = 0; // 1-12
    int journalSelectedDay = 0;
    int journalWornSelection = 0;
    float journalCalWidth = 330.0f;
    char journalWornFilter[128] = {};
    char journalNotes[2048] = {};

    // themes
    int activeTheme = 0;
    int themeBeforeDialog = 0;
    int themeSelection = 0;
    int themesIgnoreEnterFrames = 0;

    // watch database
    char databaseFilter[128] = {};
    bool databaseFocusFilter = false;
    bool databaseShowWishlist = false;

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
    bool journalFocusWornFilter = false;
    bool formFocusBrand = false;
    bool calibreFocusFilter = false;
    bool calibreFocusName = false;
    bool calibrePickerFocusFilter = false;
};
//<<
//!

#endif
