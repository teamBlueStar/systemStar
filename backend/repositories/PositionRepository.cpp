#include "PositionRepository.h"

#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <sqlite3.h>

namespace systemstar {

namespace {

using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

[[noreturn]] void throwSqliteError(sqlite3* database, const std::string& context)
{
    throw std::runtime_error(
        context + ": " + (database ? sqlite3_errmsg(database) : "SQLite error"));
}

Statement prepareStatement(sqlite3* database, const char* sql)
{
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(database, sql, -1, &statement, nullptr) != SQLITE_OK) {
        throwSqliteError(database, "No se pudo preparar la consulta");
    }

    return Statement(statement, sqlite3_finalize);
}

void checkBinding(sqlite3* database, int result)
{
    if (result != SQLITE_OK) {
        throwSqliteError(database, "No se pudo enlazar un valor");
    }
}

void bindText(sqlite3* database, sqlite3_stmt* statement, int index, const std::string& value)
{
    checkBinding(database, sqlite3_bind_text(
            statement,
            index,
            value.c_str(),
            static_cast<int>(value.size()),
            SQLITE_TRANSIENT));
}

} // namespace

PositionRepository::PositionRepository(const std::string& databasePath)
    : database_(nullptr)
{
    const std::filesystem::path path(databasePath);
    if (path.empty()) {
        throw std::invalid_argument("La ruta de la base de datos está vacía.");
    }

    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }

    if (sqlite3_open_v2(
            path.string().c_str(),
            &database_,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
            nullptr) != SQLITE_OK) {
        const std::string message = database_
            ? sqlite3_errmsg(database_)
            : "No se pudo abrir la base de datos.";
        if (database_) {
            sqlite3_close(database_);
            database_ = nullptr;
        }
        throw std::runtime_error("No se pudo abrir SQLite: " + message);
    }

    if (sqlite3_busy_timeout(database_, 5000) != SQLITE_OK) {
        throwSqliteError(database_, "No se pudo configurar SQLite");
    }
    const char* schema =
        "CREATE TABLE IF NOT EXISTS mobile_latest_positions ("
        "device_id TEXT PRIMARY KEY,"
        "latitude REAL NOT NULL,"
        "longitude REAL NOT NULL,"
        "accuracy_m REAL NOT NULL,"
        "recorded_at_ms INTEGER NOT NULL,"
        "speed_mps REAL,"
        "heading_deg REAL,"
        "received_at_ms INTEGER NOT NULL"
        ");";

    char* errorMessage = nullptr;
    if (sqlite3_exec(database_, schema, nullptr, nullptr, &errorMessage) != SQLITE_OK) {
        const std::string message = errorMessage
            ? errorMessage
            : sqlite3_errmsg(database_);
        sqlite3_free(errorMessage);
        sqlite3_close(database_);
        database_ = nullptr;
        throw std::runtime_error("No se pudo inicializar SQLite: " + message);
    }
}

PositionRepository::~PositionRepository()
{
    if (database_) {
        sqlite3_close(database_);
    }
}

bool PositionRepository::saveMobilePosition(const MobilePosition& position)
{
    auto statement = prepareStatement(
        database_,
        "INSERT INTO mobile_latest_positions "
        "(device_id, latitude, longitude, accuracy_m, recorded_at_ms, "
        "speed_mps, heading_deg, received_at_ms) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?) "
        "ON CONFLICT(device_id) DO UPDATE SET "
        "latitude = excluded.latitude, "
        "longitude = excluded.longitude, "
        "accuracy_m = excluded.accuracy_m, "
        "recorded_at_ms = excluded.recorded_at_ms, "
        "speed_mps = excluded.speed_mps, "
        "heading_deg = excluded.heading_deg, "
        "received_at_ms = excluded.received_at_ms "
        "WHERE excluded.recorded_at_ms >= mobile_latest_positions.recorded_at_ms;");

    bindText(database_, statement.get(), 1, position.deviceId);
    checkBinding(database_, sqlite3_bind_double(statement.get(), 2, position.latitude));
    checkBinding(database_, sqlite3_bind_double(statement.get(), 3, position.longitude));
    checkBinding(database_, sqlite3_bind_double(statement.get(), 4, position.accuracyMeters));
    checkBinding(database_, sqlite3_bind_int64(statement.get(), 5, position.recordedAtMs));
    if (position.speedMetersPerSecond) {
        checkBinding(database_, sqlite3_bind_double(
            statement.get(), 6, *position.speedMetersPerSecond));
    } else {
        checkBinding(database_, sqlite3_bind_null(statement.get(), 6));
    }
    if (position.headingDegrees) {
        checkBinding(database_, sqlite3_bind_double(
            statement.get(), 7, *position.headingDegrees));
    } else {
        checkBinding(database_, sqlite3_bind_null(statement.get(), 7));
    }
    checkBinding(database_, sqlite3_bind_int64(
        statement.get(), 8, position.receivedAtMs));

    if (sqlite3_step(statement.get()) != SQLITE_DONE) {
        throwSqliteError(database_, "No se pudo guardar la posición");
    }
    return sqlite3_changes(database_) > 0;
}

std::vector<MobilePosition> PositionRepository::latestMobilePositions() const
{
    auto statement = prepareStatement(
        database_,
        "SELECT device_id, latitude, longitude, accuracy_m, recorded_at_ms, "
        "speed_mps, heading_deg, received_at_ms "
        "FROM mobile_latest_positions ORDER BY device_id;");

    std::vector<MobilePosition> positions;
    int result = SQLITE_OK;
    while ((result = sqlite3_step(statement.get())) == SQLITE_ROW) {
        const auto* deviceId = sqlite3_column_text(statement.get(), 0);
        MobilePosition position{
            deviceId ? reinterpret_cast<const char*>(deviceId) : "",
            sqlite3_column_double(statement.get(), 1),
            sqlite3_column_double(statement.get(), 2),
            sqlite3_column_double(statement.get(), 3),
            sqlite3_column_int64(statement.get(), 4),
            std::nullopt,
            std::nullopt,
            sqlite3_column_int64(statement.get(), 7),
        };

        if (sqlite3_column_type(statement.get(), 5) != SQLITE_NULL) {
            position.speedMetersPerSecond = sqlite3_column_double(statement.get(), 5);
        }
        if (sqlite3_column_type(statement.get(), 6) != SQLITE_NULL) {
            position.headingDegrees = sqlite3_column_double(statement.get(), 6);
        }

        positions.push_back(std::move(position));
    }

    if (result != SQLITE_DONE) {
        throwSqliteError(database_, "No se pudieron leer las posiciones");
    }

    return positions;
}

} // namespace systemstar