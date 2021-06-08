

#pragma once
#include <toml.hpp>

#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
using namespace std;

namespace XbatConfig {
class Config {
public:
    string CurrentDir();
    void PeelFile(const string& fileName, const string& prefix,
                  const string& path);
    void PeelFile(const string& fileName);

    void Save();

    void FileChange();

protected:
    bool fileChanged = false;
    string fullPath;
    toml::table tableToml;
    std::mutex mtxFile;
};
}  // namespace XbatConfig
