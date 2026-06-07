#include "Core/Browser.hpp"

#include <iostream>

int main()
{
    const auto browser = CodeBrowser::Core::Browser{};
    std::cout << "CodeBrowser " << browser.GetVersion() << '\n';
    return 0;
}
