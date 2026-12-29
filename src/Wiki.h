#pragma once

#include <string>

/* Links to the Guild Wars 2 Wiki */
namespace Wiki
{
    /* Opens the page with that name in the browser, or the search results if there is none. */
    void Open(const std::string &name);
    /* A text that opens the wiki page when it is clicked. */
    void Link(const char *text, const std::string &page);
    void Link(const char *text);
}
