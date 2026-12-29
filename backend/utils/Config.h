#ifndef CONFIG_H
#define CONFIG_H

#include <string>

class Config {
public:
    Config();

    bool load(const std::string& filename);

    int getServerPort() const;
    int getHttpPort() const;
    std::string getBindAddress() const;
    std::string getHttpBindAddress() const;
    std::string getLogLevel() const;
    std::string getDataPath() const;
    std::string getDatabasePath() const;

private:
    int serverPort;
    int httpPort;
    std::string bindAddress;
    std::string httpBindAddress;
    std::string logLevel;
    std::string dataPath;
    std::string databasePath;
};

#endif