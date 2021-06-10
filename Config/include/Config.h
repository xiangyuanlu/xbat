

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
    string currentDir();
    void peelFile(const string &fileName, const string &prefix,
                  const string &path);
    void peelFile(const string &fileName);

    void save();

    void fileChange();

protected:
    bool fileChanged = false;
    string fullPath;
    toml::table tableToml;
    std::mutex mtxFile;
};
}  // namespace XbatConfig
