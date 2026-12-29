#include <set>

#include "Accounts.h"
#include "Settings.h"

AccountKeys Accounts::Linked()
{
    AccountKeys accounts;
    accounts.emplace_back("Main", Settings::APIKey);
    for (const auto &account : Settings::SecondaryAPIKeys)
        accounts.emplace_back(account.name, account.api_key);
    return accounts;
}

AccountKeys Accounts::WithOrderPopups()
{
    auto accounts = Linked();
    if (!Settings::OrderPopupsForAllAccounts)
        accounts.resize(1);
    std::set<std::string> keys; // only once per key
    std::erase_if(accounts, [&keys](const auto &account)
                  { return account.second.empty() || !keys.insert(account.second).second; });
    return accounts;
}
