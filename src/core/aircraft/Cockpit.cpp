// smart_levers - the loaded aircraft's cockpit: its commands and datarefs, read from its files

#include "core/aircraft/Cockpit.h"

#include <system_error>

#include "fmt/format.h"

#include "core/aircraft/CockpitCache.h"
#include "core/log/Log.h"
#include "core/util/Utils.h"

namespace sl::aircraft {

// The folders.
void Cockpit::SetFolders_cai(std::filesystem::path typesFolder, std::filesystem::path cacheFolder)
{
    mTypesFolder = std::move(typesFolder);
    mCacheFolder = std::move(cacheFolder);
}

// An aircraft was loaded.
void Cockpit::AircraftLoaded_cai(const std::filesystem::path& acfFile, const std::string& displayName)
{
    if (acfFile == mAcfFile && (Scanning_cai() || CacheIsFresh_cai(mScan)))
        return;                                         // the same aircraft again (a reload): nothing changed
    mScanner.Abort_cai();
    mAcfFile = acfFile;
    mDisplayName = displayName;
    mScan = AircraftScan{};
    mProblem.clear();
    ++mRevision;
    // The cache, when the files did not change.
    const std::filesystem::path cache = CachePathFor_cai(mCacheFolder, acfFile);
    std::error_code ec;
    if (std::filesystem::is_regular_file(cache, ec)) {
        AircraftScan cached;
        std::string error;
        if (CacheFromJson_cai(Utils::ReadAll_cai(cache), cached, error) && CacheIsFresh_cai(cached)) {
            mScan = std::move(cached);
            ++mRevision;
            LOG_INFO("cockpit: {} controls of {} from the cache", mScan.controls.size(), displayName);
            return;
        }
        LOG_INFO("cockpit: the cache of {} is old{} - reading the aircraft", displayName, error.empty() ? "" : " (" + error + ")");
    }
    StartScan_cai();
}

// Reads the aircraft again.
void Cockpit::Rescan_cai()
{
    if (!mAcfFile.empty())
        StartScan_cai();
}

// Starts the scan.
void Cockpit::StartScan_cai()
{
    if (!mTypesRead) {
        std::filesystem::path used;
        mTypes = LoadTypesFile_cai(mTypesFolder, used);
        mTypesRead = true;
        if (!used.empty())
            LOG_INFO("cockpit: switch types from {} ({} types)", Utils::Utf8_cai(used.filename()), mTypes.types.size());
        for (const std::string& problem : mTypes.problems)
            LOG_WARN("cockpit: {}: {}", Utils::Utf8_cai(used.empty() ? std::filesystem::path("types file") : used.filename()), problem);
    }
    if (mTypes.types.empty()) {
        mProblem = "the switch types file is missing (sl_manip_types.ini): reinstall the plugin";
        return;
    }
    LOG_INFO("cockpit: reading the cockpit files of {}", mDisplayName);
    mScanner.Start_cai(mAcfFile, mTypes);
}

// Takes a finished scan.
bool Cockpit::Poll_cai()
{
    std::optional<AircraftScan> result = mScanner.TakeResult_cai();
    if (!result)
        return false;
    mScan = std::move(*result);
    ++mRevision;
    if (!mScan.error.empty()) {
        mProblem = mScan.error;
        LOG_WARN("cockpit: {}", mScan.error);
        return true;
    }
    LOG_INFO("cockpit: {} controls in {} files of {}", mScan.controls.size(), mScan.files.size(), mDisplayName);
    for (std::size_t i = 0; i < mScan.problems.size() && i < 5; ++i)
        LOG_DEBUG("cockpit: {}", mScan.problems[i]);
    std::error_code ec;
    std::filesystem::create_directories(mCacheFolder, ec);
    std::string error;
    if (!Utils::WriteFileSafely_cai(CachePathFor_cai(mCacheFolder, mAcfFile), CacheToJson_cai(mScan), error))
        LOG_WARN("cockpit: the cache was not written: {}", error);
    return true;
}

// One line for people.
std::string Cockpit::Status_cai() const
{
    if (mAcfFile.empty())
        return "No aircraft loaded";
    if (Scanning_cai())
        return fmt::format("Reading the cockpit of {}... {:.0f} %", mDisplayName, Fraction_cai() * 100.0f);
    if (!mProblem.empty())
        return "Cockpit not read: " + mProblem;
    return fmt::format("{} controls in the cockpit of {}", mScan.controls.size(), mDisplayName);
}

} // namespace sl::aircraft
