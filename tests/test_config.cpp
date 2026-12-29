#include "../backend/utils/Config.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

void writeFile(const std::filesystem::path& path, const std::string& contents)
{
    std::ofstream file(path);
    assert(file.is_open());
    file << contents;
}

} // namespace

int main()
{
    const auto configPath =
        std::filesystem::temp_directory_path() /
        ("systemstar-config-test-" +
         std::to_string(std::filesystem::hash_value(
             std::filesystem::current_path())) +
         ".conf");
    Config config;

    assert(config.getServerPort() == 5000);
    assert(config.getHttpPort() == 8080);
    assert(config.getBindAddress() == "127.0.0.1");
    assert(config.getHttpBindAddress() == "127.0.0.1");
    assert(config.getDatabasePath() == "data/systemstar.sqlite3");

    writeFile(configPath,
        "[server]\n"
        "bind_address=127.0.0.2\n"
        "tcp_port=5027\n"
        "http_bind_address=0.0.0.0\n"
        "http_port=8081\n"
        "[database]\n"
        "sqlite_path=test-data/systemstar.sqlite3\n");
    assert(config.load(configPath.string()));
    assert(config.getServerPort() == 5027);
    assert(config.getHttpPort() == 8081);
    assert(config.getBindAddress() == "127.0.0.2");
    assert(config.getHttpBindAddress() == "0.0.0.0");
    assert(config.getDatabasePath() == "test-data/systemstar.sqlite3");

    writeFile(configPath,
        "[server]\n"
        "tcp_port=70000\n"
        "http_port=8082\n");
    assert(!config.load(configPath.string()));

    assert(config.getServerPort() == 5027);
    assert(config.getHttpPort() == 8081);
    assert(config.getBindAddress() == "127.0.0.2");
    assert(config.getDatabasePath() == "test-data/systemstar.sqlite3");

    writeFile(configPath,
        "[server]\n"
        "tcp_port=5028\n"
        "http_port=not-a-port\n");
    assert(!config.load(configPath.string()));

    assert(config.getServerPort() == 5027);
    assert(config.getHttpPort() == 8081);
    assert(config.getBindAddress() == "127.0.0.2");

    writeFile(configPath,
        "[database]\n"
        "sqlite_path=\n");
    assert(!config.load(configPath.string()));
    assert(config.getServerPort() == 5027);
    assert(config.getHttpPort() == 8081);
    assert(config.getDatabasePath() == "test-data/systemstar.sqlite3");

    std::filesystem::remove(configPath);
    assert(!config.load(configPath.string()));

    assert(config.getServerPort() == 5027);
    assert(config.getHttpPort() == 8081);
    assert(config.getDatabasePath() == "test-data/systemstar.sqlite3");

    return 0;
}
