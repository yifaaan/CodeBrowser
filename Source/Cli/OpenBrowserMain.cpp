#include "Cdp/CdpServer.hpp"
#include "Core/Browser.hpp"
#include "Core/Json.hpp"
#include "Kg/KnowledgeGraph.hpp"

#include <CLI/CLI.hpp>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace
{
    CodeBrowser::Core::OutputFormat ParseFormat(const std::string& value)
    {
        if (value == "md")
            return CodeBrowser::Core::OutputFormat::Markdown;
        if (value == "tree")
            return CodeBrowser::Core::OutputFormat::Tree;
        if (value == "json")
            return CodeBrowser::Core::OutputFormat::Json;
        if (value == "llm")
            return CodeBrowser::Core::OutputFormat::Llm;

        throw CLI::ValidationError{"format", "expected md, tree, json, or llm"};
    }

    void WriteFile(const std::string& path, const std::string& content)
    {
        auto file = std::ofstream{path, std::ios::binary};
        if (!file)
        {
            throw std::runtime_error{"cannot write " + path};
        }

        file << content;
    }
}

int main(int argc, char** argv)
{
    try
    {
        auto app = CLI::App{"CodeBrowser CLI"};
        app.require_subcommand(1);

        auto browser = CodeBrowser::Core::Browser{};

        auto navigateUrl = std::string{};
        auto format = std::string{"md"};
        auto interactiveOnly = false;
        auto withNav = false;
        auto withNetworkLog = false;
        auto harPath = std::string{};
        auto coveragePath = std::string{};

        auto* navigate = app.add_subcommand("navigate", "Navigate to a URL or file");
        navigate->add_option("url", navigateUrl)->required();
        navigate->add_option("-f,--format", format)->check(CLI::IsMember({"md", "tree", "json", "llm"}));
        navigate->add_flag("--interactive-only", interactiveOnly);
        navigate->add_flag("--with-nav", withNav);
        navigate->add_flag("--network-log", withNetworkLog);
        navigate->add_option("--har", harPath);
        navigate->add_option("--coverage", coveragePath);

        auto serveHost = std::string{"127.0.0.1"};
        auto servePort = std::uint16_t{9222};
        auto serveTimeout = 30;
        auto* serve = app.add_subcommand("serve", "Run CDP server skeleton");
        serve->add_option("--host", serveHost);
        serve->add_option("--port", servePort);
        serve->add_option("--timeout", serveTimeout);

        auto mapUrl = std::string{};
        auto mapOutput = std::string{"kg.json"};
        auto mapDepth = std::size_t{3};
        auto mapMaxPages = std::size_t{50};
        auto* map = app.add_subcommand("map", "Generate knowledge graph skeleton");
        map->add_option("url", mapUrl)->required();
        map->add_option("-o,--output", mapOutput);
        map->add_option("-d,--depth", mapDepth);
        map->add_option("--max-pages", mapMaxPages);

        auto* tab = app.add_subcommand("tab", "List tabs");
        auto* clean = app.add_subcommand("clean", "Clean session state");
        auto* interact = app.add_subcommand("interact", "Interaction skeleton");
        auto* repl = app.add_subcommand("repl", "REPL skeleton");
        auto* screenshot = app.add_subcommand("screenshot", "Screenshot skeleton");

        app.parse(argc, argv);

        if (*navigate)
        {
            const auto result = browser.Navigate(navigateUrl, interactiveOnly);
            std::cout << browser.Render(result, ParseFormat(format), withNav, withNetworkLog) << '\n';
            if (!harPath.empty())
            {
                WriteFile(harPath, CodeBrowser::Core::ToJson(result.Network));
            }
            if (!coveragePath.empty())
            {
                WriteFile(coveragePath, R"({"css":[],"js":[],"status":"staged"})");
            }
            return 0;
        }

        if (*serve)
        {
            static_cast<void>(serveTimeout);
            return CodeBrowser::Cdp::CdpServer{browser, serveHost, servePort}.Run();
        }

        if (*map)
        {
            WriteFile(mapOutput, CodeBrowser::Kg::KnowledgeGraph{browser}.Crawl(mapUrl, mapDepth, mapMaxPages));
            return 0;
        }

        if (*tab)
        {
            std::cout << "[]\n";
            return 0;
        }

        if (*clean)
        {
            std::cout << "clean complete\n";
            return 0;
        }

        if (*interact || *repl || *screenshot)
        {
            std::cout << "skeleton command\n";
            return 0;
        }
    }
    catch (const CLI::ParseError& error)
    {
        return CLI::App{}.exit(error);
    }
    catch (const std::exception& error)
    {
        std::cerr << "open-browser error: " << error.what() << '\n';
        return 1;
    }

    return 1;
}
