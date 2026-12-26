// smart_levers - the lookup list: ranked search of commands or datarefs

#include "core/commands/Lookup.h"

#include <algorithm>

#include "fmt/format.h"

#include "core/util/Utils.h"

namespace sl::events {

// "name" or "name[1]".
std::string LookupEntry::FullName_cai() const
{
    return index >= 0 ? fmt::format("{}[{}]", name, index) : name;
}

// Splits "name[2]".
void SplitIndex_cai(const std::string& fullName, std::string& name, int& index)
{
    name = fullName;
    index = -1;
    const std::size_t open = fullName.rfind('[');
    if (open == std::string::npos || fullName.back() != ']' || open + 2 > fullName.size() - 1)
        return;
    int number = 0;
    if (!Utils::ParseInt_cai(std::string_view(fullName).substr(open + 1, fullName.size() - open - 2), number) || number < 0)
        return;
    name = fullName.substr(0, open);
    index = number;
}

// Builds the list.
void LookupIndex::Build_cai(LookupKind kind, const CommandList& list, const std::vector<aircraft::FoundControl>& controls,
                            const CommandList* live)
{
    mEntries.clear();
    std::unordered_map<std::string, std::size_t> byName;     // FullName -> entry
    for (const CommandInfo& info : list.All_cai()) {
        LookupEntry e;
        e.name = info.name;
        e.description = info.description;
        e.type = info.type;
        e.writable = info.writable;
        e.xplane = true;
        byName.emplace(e.name, mEntries.size());
        mEntries.push_back(std::move(e));
    }
    if (live && kind == LookupKind::Dataref)
        for (const CommandInfo& info : live->All_cai()) {
            if (byName.contains(info.name))
                continue;
            LookupEntry e;
            e.name = info.name;
            e.description = info.description;
            e.type = info.type;
            e.writable = info.writable;
            e.live = true;
            byName.emplace(e.name, mEntries.size());
            mEntries.push_back(std::move(e));
        }
    const aircraft::Category want = kind == LookupKind::Command ? aircraft::Category::Command : aircraft::Category::Dataref;
    for (std::size_t c = 0; c < controls.size(); ++c) {
        const aircraft::FoundControl& control = controls[c];
        if (control.category != want)
            continue;
        for (std::size_t r = 0; r < control.refs.size(); ++r) {
            std::string name;
            int index = -1;
            SplitIndex_cai(control.refs[r], name, index);
            std::string label = control.tooltip;
            if (control.refs.size() == 2 && !label.empty())
                label += kind == LookupKind::Command ? (r == 0 ? " +" : " -") : (r == 0 ? " (1)" : " (2)");
            const std::string full = index >= 0 ? fmt::format("{}[{}]", name, index) : name;
            auto found = byName.find(full);
            if (found == byName.end()) {
                LookupEntry e;
                e.name = name;
                e.index = index;
                // An element of an X-Plane array dataref: its description and type.
                if (const auto plain = byName.find(name); index >= 0 && plain != byName.end()) {
                    e.description = mEntries[plain->second].description;
                    e.type = mEntries[plain->second].type;
                    e.writable = mEntries[plain->second].writable;
                }
                found = byName.emplace(full, mEntries.size()).first;
                mEntries.push_back(std::move(e));
            }
            LookupEntry& e = mEntries[found->second];
            if (!e.cockpit) {
                e.cockpit = true;
                e.control = static_cast<int>(c);
                e.ref = static_cast<int>(r);
            }
            if (e.label.empty())
                e.label = label;
        }
    }
    mLabel.clear();
    mName.clear();
    mLast.clear();
    mText.clear();
    mByFull.clear();
    for (const LookupEntry& e : mEntries) {
        mByFull.emplace(e.FullName_cai(), static_cast<int>(mByFull.size()));
        mLabel.push_back(Utils::Lower_cai(e.label));
        mName.push_back(Utils::Lower_cai(e.FullName_cai()));
        const std::size_t slash = e.name.rfind('/');
        mLast.push_back(Utils::Lower_cai(slash == std::string::npos ? e.name : e.name.substr(slash + 1)));
        mText.push_back(Utils::Lower_cai(e.description));
    }
}

// The cockpit's entries, by label then name.
std::vector<int> LookupIndex::Cockpit_cai() const
{
    std::vector<int> found;
    for (int i = 0; i < static_cast<int>(mEntries.size()); ++i)
        if (mEntries[static_cast<std::size_t>(i)].cockpit)
            found.push_back(i);
    auto lmbda_byLabel = [this](int a, int b) {
        const std::string& la = mLabel[static_cast<std::size_t>(a)];
        const std::string& lb = mLabel[static_cast<std::size_t>(b)];
        if (la.empty() != lb.empty())
            return !la.empty();                         // labelled ones first
        return la != lb ? la < lb : mName[static_cast<std::size_t>(a)] < mName[static_cast<std::size_t>(b)];
    };
    std::sort(found.begin(), found.end(), lmbda_byLabel);
    return found;
}

// The entry of a full name.
int LookupIndex::Find_cai(const std::string& fullName) const
{
    const auto it = mByFull.find(fullName);
    return it == mByFull.end() ? -1 : it->second;
}

// The matching entries, ranked.
LookupIndex::Result LookupIndex::Search_cai(const std::string& filter, std::size_t max, LookupSource source, bool writableOnly) const
{
    Result result;
    const std::vector<std::string> words = CommandList::Words_cai(filter);
    if (words.empty() && source == LookupSource::All)
        return result;
    auto lmbda_wanted = [&](const LookupEntry& e) {
        if (writableOnly && !e.writable)
            return false;
        switch (source) {
            case LookupSource::Cockpit: return e.cockpit;
            case LookupSource::XPlane:  return e.xplane;
            case LookupSource::Plugins: return e.live;
            case LookupSource::All:     return true;
        }
        return true;
    };
    std::vector<std::pair<int, int>> scored;             // (score, entry)
    for (std::size_t i = 0; i < mEntries.size(); ++i) {
        if (!lmbda_wanted(mEntries[i]))
            continue;
        int score = 0;
        bool all = true;
        for (const std::string& w : words) {
            int best = 0;
            if (const std::size_t at = mLabel[i].find(w); at != std::string::npos)
                best = at == 0 ? 6 : 5;
            else if (const std::size_t last = mLast[i].find(w); last != std::string::npos)
                best = last == 0 ? 4 : 3;
            else if (mName[i].find(w) != std::string::npos)
                best = 2;
            else if (mText[i].find(w) != std::string::npos)
                best = 1;
            if (best == 0) {
                all = false;
                break;
            }
            score += best;
        }
        if (!all)
            continue;
        if (mEntries[i].cockpit)
            score += 1;                                    // the aircraft's own a little higher
        if (!mEntries[i].writable)
            score -= 2;                                    // read-only datarefs cannot be used: lower
        scored.emplace_back(score, static_cast<int>(i));
    }
    result.total = scored.size();
    auto lmbda_rank = [this](const std::pair<int, int>& a, const std::pair<int, int>& b) {
        if (a.first != b.first)
            return a.first > b.first;
        const std::string& na = mName[static_cast<std::size_t>(a.second)];
        const std::string& nb = mName[static_cast<std::size_t>(b.second)];
        return na.size() != nb.size() ? na.size() < nb.size() : na < nb;   // shorter (more general) first
    };
    const std::size_t keep = std::min(max, scored.size());
    std::partial_sort(scored.begin(), scored.begin() + static_cast<long>(keep), scored.end(), lmbda_rank);
    for (std::size_t i = 0; i < keep; ++i)
        result.hits.push_back(scored[i].second);
    return result;
}

// The hits grouped by folder.
std::vector<LookupIndex::Group> LookupIndex::Group_cai(const std::vector<int>& hits) const
{
    std::vector<Group> groups;
    std::unordered_map<std::string, std::size_t> byFolder;
    for (int hit : hits) {
        const std::string& name = mEntries[static_cast<std::size_t>(hit)].name;
        const std::size_t slash = name.rfind('/');
        const std::string folder = slash == std::string::npos ? std::string() : name.substr(0, slash);
        auto [it, added] = byFolder.emplace(folder, groups.size());
        if (added)
            groups.push_back(Group{folder, {}});
        groups[it->second].entries.push_back(hit);
    }
    return groups;
}

} // namespace sl::events
