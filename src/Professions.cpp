#include <array>

#include "Professions.h"
#include "Shared.h"

namespace
{
    /* in the order of Mumble::EProfession, which starts with None */
    const std::array PROFESSIONS = {
        Profession{"Guardian", ImVec4(0.45f, 0.76f, 0.85f, 1.0f)},
        Profession{"Warrior", ImVec4(1.00f, 0.82f, 0.40f, 1.0f)},
        Profession{"Engineer", ImVec4(0.82f, 0.61f, 0.35f, 1.0f)},
        Profession{"Ranger", ImVec4(0.55f, 0.86f, 0.51f, 1.0f)},
        Profession{"Thief", ImVec4(0.75f, 0.56f, 0.58f, 1.0f)},
        Profession{"Elementalist", ImVec4(0.96f, 0.54f, 0.53f, 1.0f)},
        Profession{"Mesmer", ImVec4(0.71f, 0.47f, 0.84f, 1.0f)},
        Profession{"Necromancer", ImVec4(0.32f, 0.65f, 0.44f, 1.0f)},
        Profession{"Revenant", ImVec4(0.82f, 0.43f, 0.35f, 1.0f)},
    };
}

const Profession *Professions::Current()
{
    if (Globals::MumbleIdentity == nullptr)
        return nullptr;

    const auto index = static_cast<size_t>(Globals::MumbleIdentity->Profession);
    return index >= 1 && index <= PROFESSIONS.size() ? &PROFESSIONS[index - 1] : nullptr;
}
