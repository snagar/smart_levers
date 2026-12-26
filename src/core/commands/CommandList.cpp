// smart_levers - X-Plane's command list as a tree, with a filter

#include "core/commands/CommandList.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

#include "fmt/format.h"

namespace sl::events {

namespace {

// `text` in lower case.
std::string Lower_cai(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// The child of `node` labelled `label` (made when missing).
CommandNode& Child_cai(CommandNode& node, const std::string& label)
{
    for (CommandNode& child : node.children)
        if (child.command < 0 && child.label == label)
            return child;
    node.children.push_back(CommandNode{label, -1, {}});
    return node.children.back();
}

} // namespace

// Reads `file`.
bool CommandList::Load_cai(const std::filesystem::path& file, Datarefs datarefs)
{
    std::ifstream in(file, std::ios::binary);
    if (!in)
        return false;
    std::stringstream text;
    text << in.rdbuf();
    Parse_cai(text.str(), datarefs);
    return true;
}

// Reads the lines.
void CommandList::Parse_cai(const std::string& text, Datarefs datarefs)
{
    mAll.clear();
    mLower.clear();
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (datarefs == Datarefs::Yes) {
            // name \t type \t y/n \t units \t description (the last ones may be missing)
            std::vector<std::string> fields;
            std::size_t from = 0;
            for (std::size_t tab = line.find('\t'); ; tab = line.find('\t', from)) {
                fields.push_back(line.substr(from, tab == std::string::npos ? std::string::npos : tab - from));
                if (tab == std::string::npos)
                    break;
                from = tab + 1;
            }
            const std::string name(fields[0].substr(0, fields[0].find(' ')));
            if (name.empty() || name.find('/') == std::string::npos || fields.size() < 2)
                continue;                                  // the version line, or not a dataref
            CommandInfo info{name, {}, fields[1], fields.size() < 3 || fields[2] != "n"};
            const std::string units = fields.size() > 3 && fields[3] != "???" ? fields[3] : std::string();
            const std::string what = fields.size() > 4 ? fields[4] : std::string();
            info.description = units.empty() ? what : what.empty() ? units : fmt::format("{} ({})", what, units);
            mLower.push_back(Lower_cai(name + " " + info.description));
            mAll.push_back(std::move(info));
            continue;
        }
        const std::size_t end = line.find_first_of(" \t");
        const std::string name = line.substr(0, end);
        if (name.empty() || name.find('/') == std::string::npos)
            continue;                                      // not a command line
        std::string description;
        if (end != std::string::npos) {
            const std::size_t start = line.find_first_not_of(" \t", end);
            if (start != std::string::npos)
                description = line.substr(start);
        }
        mLower.push_back(Lower_cai(name + " " + description));
        mAll.push_back(CommandInfo{name, std::move(description), {}, true});
    }
}

// Adds one entry.
void CommandList::Add_cai(CommandInfo info)
{
    mLower.push_back(Lower_cai(info.name + " " + info.description));
    mAll.push_back(std::move(info));
}

// The entry named `name`.
const CommandInfo* CommandList::Find_cai(const std::string& name) const
{
    for (const CommandInfo& info : mAll)
        if (info.name == name)
            return &info;
    return nullptr;
}

// The filter's words.
std::vector<std::string> CommandList::Words_cai(const std::string& filter)
{
    std::vector<std::string> words;
    std::istringstream in(Lower_cai(filter));
    std::string word;
    while (in >> word)
        words.push_back(word);
    return words;
}

// True when `index` has every word.
bool CommandList::Matches_cai(int index, const std::vector<std::string>& words) const
{
    if (index < 0 || index >= static_cast<int>(mLower.size()))
        return false;
    const std::string& text = mLower[static_cast<std::size_t>(index)];
    return std::all_of(words.begin(), words.end(), [&text](const std::string& w) { return text.find(w) != std::string::npos; });
}

// The tree of the matching commands.
CommandNode CommandList::Tree_cai(const std::string& filter) const
{
    const std::vector<std::string> words = Words_cai(filter);
    CommandNode root;
    for (int i = 0; i < static_cast<int>(mAll.size()); ++i) {
        if (!words.empty() && !Matches_cai(i, words))
            continue;
        const std::string& name = mAll[static_cast<std::size_t>(i)].name;
        CommandNode* node = &root;
        std::size_t from = 0;
        for (std::size_t slash = name.find('/'); slash != std::string::npos; slash = name.find('/', from)) {
            node = &Child_cai(*node, name.substr(from, slash - from));
            from = slash + 1;
        }
        node->children.push_back(CommandNode{name.substr(from), i, {}});
    }
    return root;
}

} // namespace sl::events
