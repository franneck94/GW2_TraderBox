#pragma once

#include <string>
#include <utility>
#include <vector>

using AccountKeys = std::vector<std::pair<std::string, std::string>>; // name and API key

namespace Accounts
{
    /* main account first, then any secondary keys the user added in Settings */
    AccountKeys Linked();
    /* The main account, and the others if they have popups, too */
    AccountKeys WithOrderPopups();
}
