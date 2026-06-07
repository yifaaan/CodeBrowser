#pragma once

#include <algorithm>
#include <cstdint>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>

namespace CodeBrowser::Debug
{
    struct NetworkRecord
    {
        std::size_t Id = 0;
        std::string Method = "GET";
        std::string Type = "document";
        std::string Initiator = "navigation";
        std::string Description = "document - navigation";
        std::string Url;
        std::uint16_t Status = 0;
        std::string ContentType;
        std::size_t BodySize = 0;
        std::uint64_t TimingMs = 0;
    };

    class NetworkLog
    {
    public:
        void Add(NetworkRecord record);
        [[nodiscard]] const std::vector<NetworkRecord>& Records() const noexcept;
        [[nodiscard]] std::size_t TotalRequests() const noexcept;
        [[nodiscard]] std::size_t TotalBytes() const noexcept;
        [[nodiscard]] std::size_t FailedRequests() const noexcept;

    private:
        std::vector<NetworkRecord> _records;
    };

    void to_json(nlohmann::json& json, const NetworkRecord& record);
    void from_json(const nlohmann::json& json, NetworkRecord& record);
    void to_json(nlohmann::json& json, const NetworkLog& log);
    void from_json(const nlohmann::json& json, NetworkLog& log);
}
