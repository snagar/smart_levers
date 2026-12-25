// smart_levers - the loaded aircraft's cockpit: its commands and datarefs, read from its files
//
// When an aircraft is loaded, its cockpit files are read in a background thread (Scanner: the .acf's objects,
// their ATTR_manip_ lines), or taken from the cache when nothing changed. The lookup lists then offer the
// aircraft's own commands and datarefs, with the cockpit's tooltips as labels. Drawing / flight loop thread only
// (the scan runs in its own thread). No X-Plane calls: the plugin passes the .acf path.

#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "core/aircraft/ManipTypes.h"
#include "core/aircraft/ObjScan.h"
#include "core/aircraft/Scanner.h"

namespace sl::aircraft {

class Cockpit {
public:
    // `typesFolder`: where sl_manip_types.ini is (the plugin folder); `cacheFolder`: <plugin>/cache.
    void SetFolders_cai(std::filesystem::path typesFolder, std::filesystem::path cacheFolder);
    // Aircraft `acfFile` (full path) was loaded: the cache when fresh, else a scan starts.
    void AircraftLoaded_cai(const std::filesystem::path& acfFile, const std::string& displayName);
    // Reads the aircraft again (the cache is ignored).
    void Rescan_cai();
    // Stops a running scan (plugin stop).
    void Stop_cai() { mScanner.Abort_cai(); }
    // Every frame: takes a finished scan, writes the cache. True when new controls arrived.
    bool Poll_cai();

    bool Scanning_cai() const { return mScanner.Running_cai(); }
    float Fraction_cai() const { return mScanner.Fraction_cai(); }
    const std::string& Aircraft_cai() const { return mDisplayName; }
    const std::vector<FoundControl>& Controls_cai() const { return mScan.controls; }
    // Grows with every new list (pages rebuild their lookups by it).
    std::size_t Revision_cai() const { return mRevision; }
    // One line for people: "Reading the cockpit... 40 %", "120 controls in the cockpit", a problem.
    std::string Status_cai() const;

private:
    // Starts the scan of mAcfFile.
    void StartScan_cai();

    std::filesystem::path mTypesFolder;
    std::filesystem::path mCacheFolder;
    std::filesystem::path mAcfFile;
    std::string           mDisplayName;
    ManipTypeSet          mTypes;
    bool                  mTypesRead = false;
    Scanner               mScanner;
    AircraftScan          mScan;
    std::size_t           mRevision = 0;
    std::string           mProblem;
};

} // namespace sl::aircraft
