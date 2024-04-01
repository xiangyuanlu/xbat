
#include <Config.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <spdlog/spdlog.h>

#include <cmrc/cmrc.hpp>
#include <fstream>

CMRC_DECLARE(toml);

namespace Xbat {
namespace Config {
string Config::CurrentDir() {
    char buffer[128];
    int i;
    int rslt = readlink("/proc/self/exe", buffer, 128);
    if (rslt < 0 || (rslt >= 128)) {
        return nullptr;
    }
    buffer[rslt] = '\0';
    for (i = rslt; i >= 0; i--) {
        if (buffer[i] == '/') {
            buffer[i + 1] = '\0';
            break;
        }
    }

    return string(buffer);
}

void Config::PeelFile(const string &fileName, const string &prefix,
                      const string &path) {

}

void Config::PeelFile(const string &fileName) {
    string fullPath = CurrentDir() + "/Config";
    if (access(fullPath.c_str(), F_OK) != 0) {
        // mkdir(fullPath.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
        mkdir(fullPath.c_str(), 0750);
    }
    fullPath += "/" + fileName;
    bool fileOK = true;
    if (access(fullPath.c_str(), F_OK) != 0) {
        fileOK = false;
    } else {
        struct stat statbuf;
        stat(fullPath.c_str(), &statbuf);
        int size = statbuf.st_size;
        if (size <= 0) {
            fileOK = false;
        }
    }
    if (!fileOK) {
        auto fs = cmrc::toml::get_filesystem();
        auto cfgToml = fs.open("toml/" + fileName);
        int fd = open(fullPath.c_str(), O_RDWR | O_CREAT, 0640);
        if (fd >= 0) {
            write(fd, cfgToml.cbegin(), cfgToml.size());
            close(fd);
            system("sync");
        }
    }
}

void Config::FileChange() {
    std::unique_lock<mutex> lk(mtxFile_);
    fileChanged_ = true;
}

void Config::Save() {
    std::unique_lock<mutex> lk(mtxFile_);
    if (fileChanged_) {
        std::ofstream fout(fullPath_);

        if (fout.is_open()) {
            fout << tableToml_;
            fout.close();
            fileChanged_ = false;
            system("sync");
        } else {
            SPDLOG_ERROR("Config Save error, fullPath_:{0}", fullPath_.c_str());
        }
    }
}

}
}