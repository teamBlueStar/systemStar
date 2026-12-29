#ifndef POSITION_REPOSITORY_H
#define POSITION_REPOSITORY_H

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct sqlite3;

namespace systemstar {

struct MobilePosition {
    std::string deviceId;
    double latitude;
    double longitude;
    double accuracyMeters;
    std::int64_t recordedAtMs;
    std::optional<double> speedMetersPerSecond;
    std::optional<double> headingDegrees;
    std::int64_t receivedAtMs;
};

class PositionRepository {
public:
    explicit PositionRepository(const std::string& databasePath);
    ~PositionRepository();

    PositionRepository(const PositionRepository&) = delete;
    PositionRepository& operator=(const PositionRepository&) = delete;

    bool saveMobilePosition(const MobilePosition& position);
    std::vector<MobilePosition> latestMobilePositions() const;

private:
    sqlite3* database_;
};

} // namespace systemstar

#endif