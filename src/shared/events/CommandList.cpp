// smart_levers - X-Plane's command list as a tree, with a filter

#include "shared/events/CommandList.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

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
bool CommandList::Load_cai(const std::filesystem::path& file)
{
    std::ifstream in(file, std::ios::binary);
    if (!in)
        return false;
    std::stringstream text;
    text << in.rdbuf();
    Parse_cai(text.str());
    return true;
}

// Reads the lines.
void CommandList::Parse_cai(const std::string& text)
{
    mAll.clear();
    mLower.clear();
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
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
        mAll.push_back(CommandInfo{name, std::move(description)});
    }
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
