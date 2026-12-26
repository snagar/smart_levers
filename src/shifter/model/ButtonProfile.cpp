// smart_levers - Button Shifter: a button profile - sets of button actions

#include "shifter/model/ButtonProfile.h"

#include "fmt/format.h"

#include "core/util/Utils.h"

namespace sl::shifter {

// One set, "Set 1", when there is none.
void ButtonProfile::EnsureOneSet_cai()
{
    if (sets.empty())
        sets.push_back(ButtonSet{"Set 1", {}});
}

// How many slots have an action.
int ButtonProfile::UsedSlots_cai() const
{
    int used = 0;
    for (const ButtonSet& set : sets)
        for (const Action& a : set.slots)
            used += a.kind == ActionKind::None ? 0 : 1;
    return used;
}

// The press's name.
const char* PressName_cai(Press press)
{
    return press == Press::Repeat ? "repeat" : press == Press::Hold ? "hold" : "tap";
}

// The dataref mode's name.
const char* DrefModeName_cai(DrefMode mode)
{
    return mode == DrefMode::Set ? "set" : mode == DrefMode::Step ? "step" : mode == DrefMode::Hold ? "hold" : "cycle";
}

// One line for a slot.
std::string ActionSummary_cai(const Action& action)
{
    if (action.kind == ActionKind::Command)
        return action.command.empty() ? std::string("(no command yet)") : fmt::format("{} ({})", action.command, PressName_cai(action.press));
    if (action.kind != ActionKind::Dataref)
        return {};
    const std::string name = action.dataref.empty() ? std::string("(no dataref yet)") : action.dataref;
    const std::string index = action.index >= 0 ? fmt::format(" [{}]", action.index) : std::string();
    switch (action.mode) {
        case DrefMode::Set:   return fmt::format("{}{} = {}", name, index, FormatValues_cai(action.values));
        case DrefMode::Cycle: return fmt::format("{}{} cycle {}", name, index, FormatValues_cai(action.values));
        case DrefMode::Hold:
            return fmt::format("{}{} hold {:g}, release {:g}", name, index, action.values.empty() ? 1.0 : action.values[0],
                               action.values.size() < 2 ? 0.0 : action.values[1]);
        case DrefMode::Step:
            return fmt::format("{}{} {}{:g} in {:g}..{:g}{}", name, index, action.step >= 0.0 ? "+" : "", action.step, action.min,
                               action.max, action.wrap ? " wrap" : "");
    }
    return {};
}

// The values as text.
std::string FormatValues_cai(const std::vector<double>& values)
{
    std::string text;
    for (double v : values)
        text += fmt::format("{}{:g}", text.empty() ? "" : ", ", v);
    return text;
}

// The values typed.
bool ParseValues_cai(const std::string& text, std::vector<double>& values)
{
    std::vector<double> parsed;
    std::string word;
    auto lmbda_flush = [&]() -> bool {
        if (word.empty())
            return true;
        double v = 0.0;
        if (!Utils::ParseFloat_cai(word, v))
            return false;
        parsed.push_back(v);
        word.clear();
        return true;
    };
    for (char c : text) {
        if (c == ',' || c == ';' || c == ' ' || c == '\t') {
            if (!lmbda_flush())
                return false;
        } else {
            word += c;
        }
    }
    if (!lmbda_flush())
        return false;
    values = std::move(parsed);
    return true;
}

} // namespace sl::shifter
