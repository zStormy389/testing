#pragma once
#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_set>

namespace fresh {
    inline constexpr int pageSize = 10;
    inline constexpr int batchLimit = 6;
    inline constexpr int replayBatchLimit = 12;
    constexpr int timedCategory(int id) { return id <= 0 ? -1 : (id <= 100000 ? 0 : (id <= 200000 ? 1 : 2)); }
    inline int parseTotal(std::string_view info) {
        if (info.empty()) return 0;
        int total = 0;
        auto result = std::from_chars(info.data(), info.data() + info.size(), total);
        return result.ec == std::errc{} && total > 0 ? total : 0;
    }
    inline std::string normalize(std::string_view s) {
        std::string result;
        for (unsigned char ch : s) result += static_cast<char>(std::tolower(ch));
        auto first = result.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return {};
        return result.substr(first, result.find_last_not_of(" \t\r\n") - first + 1);
    }
    inline bool replayMatches(std::string_view query, std::string_view name, int id, int timelyID) {
        auto q = normalize(query);
        if (q.empty()) return true;
        if (q.front() == '#') {
            auto number = q.substr(1);
            return timelyID > 0 && (number == std::to_string(timelyID) || number == std::to_string(timelyID % 100000));
        }
        if (std::all_of(q.begin(), q.end(), [](unsigned char c) { return std::isdigit(c); })) {
            return q == std::to_string(id) || (timelyID > 0 && (q == std::to_string(timelyID) || q == std::to_string(timelyID % 100000))) || normalize(name).find(q) != std::string::npos;
        }
        return normalize(name).find(q) != std::string::npos;
    }
    struct Paging {
        int nextSource = 0;
        int page = 0;
        int batch = 0;
        bool exhausted = false;
        std::unordered_set<std::string> seen;
        std::unordered_set<std::string> sourceKeys;
        std::unordered_set<std::string> sourcePages;
        bool beginKey(std::string const& key) { return !key.empty() && sourceKeys.insert(key).second; }
        void cancelKey(std::string const& key) { sourceKeys.erase(key); }
        bool acceptPage(std::string const& signature) { return sourcePages.insert(signature).second; }
        std::size_t start() const { return static_cast<std::size_t>(page) * pageSize; }
        std::size_t end() const { return start() + pageSize; }
        bool full(std::size_t count) const { return count >= end(); }
        bool hasNext(std::size_t count) const { return count > end() || !exhausted; }
        bool shouldScan(std::size_t count, int limit = batchLimit) const { return !exhausted && !full(count) && batch < limit; }
        bool accept(int id, int timelyID = 0) {
            return seen.insert(std::to_string(id) + ":" + std::to_string(timelyID)).second;
        }
        void consumed(int rawCount, int total) {
            ++batch;
            ++nextSource;
            exhausted = rawCount == 0 || (total > 0 && nextSource * pageSize >= total) || (total <= 0 && rawCount < pageSize);
        }
    };
}
