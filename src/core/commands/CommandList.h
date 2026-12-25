// smart_levers - X-Plane's command list (Resources/plugins/Commands.txt) as a tree, with a filter
//
// X-Plane has no API to list commands, so the standard ones come from Commands.txt: one per line, the name,
// spaces, the description. The tree splits each name at '/': sim > engines > thrust_reverse_toggle.
// The filter takes words in any order ("rev thrust"); a command matches when its name or description has
// every word (any case). Plain C++ (no X-Plane): whether X-Plane knows a command is asked by the page.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace sl::events {

struct CommandInfo {
    std::string name;           // "sim/engines/thrust_reverse_toggle"
    std::string description;    // "Toggle thrust reversers."
};

// One node of the tree: a folder (children) or a command (command >= 0).
struct CommandNode {
    std::string              label;        // this part of the path
    int                      command = -1; // index in CommandList::All_cai(), -1 = a folder
    std::vector<CommandNode> children;
};

class CommandList {
public:
    // Reads `file`; false when it cannot be read (the list stays empty).
    bool Load_cai(const std::filesystem::path& file);
    // Reads the lines of `text` (the file's content).
    void Parse_cai(const std::string& text);
    const std::vector<CommandInfo>& All_cai() const { return mAll; }
    // True when `index` matches the filter `words` (already lower case, split).
    bool Matches_cai(int index, const std::vector<std::string>& words) const;
    // The tree of the commands that match `filter` (empty = all).
    CommandNode Tree_cai(const std::string& filter) const;
    // The filter's words, lower case.
    static std::vector<std::string> Words_cai(const std::string& filter);

private:
    std::vector<CommandInfo> mAll;
    std::vector<std::string> mLower;        // name + " " + description, lower case (for the filter)
};

} // namespace sl::events
