#include "Core/PageLoader.hpp"

#include "Core/UrlTools.hpp"

#include <cpr/cpr.h>
#include <fstream>
#include <sstream>
#include <spdlog/spdlog.h>
#include <utility>

namespace
{
    std::string FilePathFromUrl(std::string_view value)
    {
        auto result = std::string{value};
        constexpr auto filePrefix = std::string_view{"file://"};
        if (result.starts_with(filePrefix))
        {
            result.erase(0, filePrefix.size());
            if (result.size() >= 3 && result[0] == '/' && result[2] == ':')
            {
                result.erase(0, 1);
            }
        }

        return result;
    }

    std::string ExtractTitle(std::string_view html)
    {
        const auto start = html.find("<title>");
        const auto end = html.find("</title>");
        if (start == std::string_view::npos || end == std::string_view::npos || end < start)
        {
            return {};
        }

        return std::string{html.substr(start + 7, end - start - 7)};
    }
}

namespace CodeBrowser::Core
{
    PageLoader::PageLoader(BrowserConfig config)
        : _config(std::move(config))
    {
    }

    PageSnapshot PageLoader::Load(std::string_view url, Debug::NetworkLog& networkLog) const
    {
        const auto normalizedUrl = NormalizeUrl(url);
        if (IsHttpUrl(normalizedUrl))
        {
            return LoadHttp(normalizedUrl, networkLog);
        }

        return LoadFile(normalizedUrl, url, networkLog);
    }

    PageSnapshot PageLoader::LoadFile(std::string_view path, std::string_view originalUrl, Debug::NetworkLog& networkLog) const
    {
        const auto filePath = FilePathFromUrl(path);
        auto file = std::ifstream{filePath, std::ios::binary};
        if (!file)
        {
            spdlog::warn("File load failed for {}; using placeholder", filePath);
            return LoadPlaceholder(originalUrl, networkLog);
        }

        auto buffer = std::ostringstream{};
        buffer << file.rdbuf();
        auto html = buffer.str();

        networkLog.Add({
            .Url = std::string{originalUrl},
            .Status = 200,
            .ContentType = "text/html",
            .BodySize = html.size(),
        });

        return {
            .Url = std::string{originalUrl},
            .Status = 200,
            .ContentType = "text/html",
            .Title = ExtractTitle(html),
            .Html = std::move(html),
        };
    }

    PageSnapshot PageLoader::LoadHttp(std::string_view url, Debug::NetworkLog& networkLog) const
    {
        const auto response = cpr::Get(
            cpr::Url{std::string{url}},
            cpr::Header{{"User-Agent", _config.UserAgent}},
            cpr::Timeout{static_cast<int>(_config.TimeoutMs)});

        if (response.error.code != cpr::ErrorCode::OK)
        {
            spdlog::warn("HTTP fetch failed for {}: {}; using placeholder", url, response.error.message);
            return LoadPlaceholder(url, networkLog);
        }

        networkLog.Add({
            .Url = std::string{url},
            .Status = static_cast<std::uint16_t>(response.status_code),
            .ContentType = response.header.contains("content-type") ? response.header.at("content-type") : "text/html",
            .BodySize = response.text.size(),
            .TimingMs = static_cast<std::uint64_t>(response.elapsed * 1000.0),
        });

        return {
            .Url = std::string{url},
            .Status = static_cast<std::uint16_t>(response.status_code),
            .ContentType = response.header.contains("content-type") ? response.header.at("content-type") : "text/html",
            .Title = ExtractTitle(response.text),
            .Html = response.text,
        };
    }

    PageSnapshot PageLoader::LoadPlaceholder(std::string_view url, Debug::NetworkLog& networkLog) const
    {
        auto html = std::string{"<html><head><title>CodeBrowser Placeholder</title></head><body><h1>CodeBrowser Placeholder</h1><p>Page content is unavailable.</p></body></html>"};
        networkLog.Add({
            .Url = std::string{url},
            .Status = 200,
            .ContentType = "text/html",
            .BodySize = html.size(),
        });

        return {
            .Url = std::string{url},
            .Status = 200,
            .ContentType = "text/html",
            .Title = "CodeBrowser Placeholder",
            .Html = std::move(html),
        };
    }
}
