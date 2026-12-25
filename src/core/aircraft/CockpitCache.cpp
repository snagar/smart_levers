// smart_levers - the cockpit scan of an aircraft, kept in <plugin>/cache/

#include "core/aircraft/CockpitCache.h"

#include "nlohmann/json.hpp"

#include "core/util/Utils.h"

namespace sl::aircraft {

namespace {

using json = nlohmann::json;
constexpr int kFormat = 1;

// "command" / "dataref" / "device".
const char* CategoryName_cai(Category category)
{
    return category == Category::Dataref ? "dataref" : category == Category::CantSync ? "device" : "command";
}

} // namespace

// The cache file of an .acf.
std::filesystem::path CachePathFor_cai(const std::filesystem::path& cacheFolder, const std::filesystem::path& acfFile)
{
    const std::string path = Utils::Lower_cai(acfFile.lexically_normal().generic_string());
    return cacheFolder / (Utils::SafeFileName_cai(Utils::Utf8_cai(acfFile.stem())) + "_" + Utils::Hash_cai(path) + ".json");
}

// The scan as JSON.
std::string CacheToJson_cai(const AircraftScan& scan)
{
    json root;
    root["_warning"] = "Made by Smart Levers from the aircraft's cockpit files; made again when they change. Safe to delete.";
    root["format"] = kFormat;
    root["acf"] = Utils::Utf8_cai(scan.acfFile);
    root["acf_stamp"] = scan.acfStamp;
    json files = json::array();
    for (const ScannedFile& file : scan.files)
        files.push_back({{"path", Utils::Utf8_cai(file.path)}, {"exists", file.exists}, {"stamp", file.stamp}});
    root["files"] = std::move(files);
    json controls = json::array();
    for (const FoundControl& c : scan.controls)
        controls.push_back({{"type", c.type}, {"kind", CategoryName_cai(c.category)}, {"refs", c.refs}, {"tip", c.tooltip},
                            {"file", c.objFile}, {"params", c.params}, {"areas", c.clickAreas}});
    root["controls"] = std::move(controls);
    return root.dump(1);
}

// The JSON back into a scan.
bool CacheFromJson_cai(const std::string& text, AircraftScan& scan, std::string& error)
{
    try {
        const json root = json::parse(text);
        if (root.value("format", 0) != kFormat) {
            error = "another cache format";
            return false;
        }
        AircraftScan read;
        read.acfFile = Utils::PathFromUtf8_cai(root.at("acf").get<std::string>());
        read.acfStamp = root.at("acf_stamp").get<std::string>();
        for (const json& f : root.at("files")) {
            ScannedFile file;
            file.path = Utils::PathFromUtf8_cai(f.at("path").get<std::string>());
            file.exists = f.value("exists", false);
            file.stamp = f.value("stamp", std::string());
            read.files.push_back(std::move(file));
        }
        for (const json& c : root.at("controls")) {
            FoundControl control;
            control.type = c.at("type").get<std::string>();
            const std::string kind = c.value("kind", std::string("command"));
            control.category = kind == "dataref" ? Category::Dataref : kind == "device" ? Category::CantSync : Category::Command;
            control.refs = c.at("refs").get<std::vector<std::string>>();
            control.tooltip = c.value("tip", std::string());
            control.objFile = c.value("file", std::string());
            control.params = c.value("params", std::vector<std::string>());
            control.clickAreas = c.value("areas", std::size_t{1});
            read.controls.push_back(std::move(control));
        }
        scan = std::move(read);
        return true;
    } catch (const json::exception& e) {
        error = e.what();
        return false;
    }
}

// True when nothing changed since the scan.
bool CacheIsFresh_cai(const AircraftScan& scan)
{
    if (scan.acfStamp.empty() || Utils::FileStamp_cai(scan.acfFile) != scan.acfStamp)
        return false;
    std::error_code ec;
    for (const ScannedFile& file : scan.files) {
        if (std::filesystem::is_regular_file(file.path, ec) != file.exists)
            return false;
        if (file.exists && Utils::FileStamp_cai(file.path) != file.stamp)
            return false;
    }
    return true;
}

} // namespace sl::aircraft
