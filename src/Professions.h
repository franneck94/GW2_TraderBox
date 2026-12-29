#pragma once

#include "imgui.h"

struct Profession
{
    const char *name;
    ImVec4 color;
};

namespace Professions
{
    /* Of the character that is being played, nullptr if it is not known (yet). */
    const Profession *Current();
}
