#include "Debug/NetworkLog.hpp"

#include <nlohmann/json.hpp>
#include <numeric>
#include <utility>

namespace CodeBrowser::Debug
{
    void NetworkLog::Add(NetworkRecord record)
    {
        record.Id = _records.size() + 1;
        _records.push_back(std::move(record));
    }

    const std::vector<NetworkRecord>& NetworkLog::Records() const noexcept
    {
        return _records;
    }

    std::size_t NetworkLog::TotalRequests() const noexcept
    {
        return _records.size();
    }

    std::size_t NetworkLog::TotalBytes() const noexcept
    {
        return std::accumulate(_records.begin(), _records.end(), std::size_t{0}, [](auto total, const auto& record) {
            return total + record.BodySize;
        });
    }

    std::size_t NetworkLog::FailedRequests() const noexcept
    {
        return static_cast<std::size_t>(std::count_if(_records.begin(), _records.end(), [](const auto& record) {
            return record.Status == 0 || record.Status >= 400;
        }));
    }

    void to_json(nlohmann::json& json, const NetworkRecord& record)
    {
        json = {
            {"id", record.Id},
            {"method", record.Method},
            {"type", record.Type},
            {"initiator", record.Initiator},
            {"description", record.Description},
            {"url", record.Url},
            {"status", record.Status},
            {"content_type", record.ContentType},
            {"body_size", record.BodySize},
            {"timing_ms", record.TimingMs},
        };
    }

    void from_json(const nlohmann::json& json, NetworkRecord& record)
    {
        record.Id = json.value("id", std::size_t{0});
        record.Method = json.value("method", std::string{"GET"});
        record.Type = json.value("type", std::string{"document"});
        record.Initiator = json.value("initiator", std::string{"navigation"});
        record.Description = json.value("description", std::string{"document - navigation"});
        record.Url = json.value("url", std::string{});
        record.Status = json.value("status", std::uint16_t{0});
        record.ContentType = json.value("content_type", std::string{});
        record.BodySize = json.value("body_size", std::size_t{0});
        record.TimingMs = json.value("timing_ms", std::uint64_t{0});
    }

    void to_json(nlohmann::json& json, const NetworkLog& log)
    {
        json = {
            {"records", log.Records()},
            {"total_requests", log.TotalRequests()},
            {"total_bytes", log.TotalBytes()},
            {"failed_requests", log.FailedRequests()},
        };
    }

    void from_json(const nlohmann::json& json, NetworkLog& log)
    {
        log = NetworkLog{};
        for (const auto& item : json.value("records", nlohmann::json::array()))
        {
            auto record = item.get<NetworkRecord>();
            log.Add(std::move(record));
        }
    }
}
