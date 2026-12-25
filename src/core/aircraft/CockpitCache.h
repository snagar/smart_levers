// smart_levers - the cockpit scan of an aircraft, kept in <plugin>/cache/ so the next load is instant
//
// One JSON file per .acf (its name and a hash of its full path). It is used again only while the .acf and every
// object file read have the same size and time as when it was made; otherwise the aircraft is read again. Kept in
// the plugin folder, not the aircraft's: aircraft installers replace their folder. Plain C++ (no X-Plane).

#pragma once

#include <filesystem>
#include <string>

#include "core/aircraft/ObjScan.h"

namespace sl::aircraft {

// <cache folder>/<acf name>_<hash of its path>.json.
std::filesystem::path CachePathFor_cai(const std::filesystem::path& cacheFolder, const std::filesystem::path& acfFile);
// The scan as the file's text / the text back into a scan (false with `error`).
std::string CacheToJson_cai(const AircraftScan& scan);
bool CacheFromJson_cai(const std::string& text, AircraftScan& scan, std::string& error);
// True when the .acf and every file of `scan` still have the stamps it was made with.
bool CacheIsFresh_cai(const AircraftScan& scan);

} // namespace sl::aircraft
