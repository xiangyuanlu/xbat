
#include <Config.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>

CMRC_DECLARE(toml);
CMRC_DECLARE(misc);

namespace XbatConfig {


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
void Config::PeelFile(const string& fileName, const string& prefix,
                      const string& path) {
    string filePath;
    if (path.empty()) {
        filePath = CurrentDir() + "/" + fileName;
    } else {
        filePath = path + "/" + fileName;
    }
    bool fileOK = true;
    if (access(filePath.c_str(), F_OK) != 0) {
        fileOK = fileOK;
    } else {
        struct stat statbuf;
        stat(filePath.c_str(), &statbuf);
        int size = statbuf.st_size;
        if (size <= 0) {
            fileOK = false;
        }
    }
    if (fileOK == false) {
        if (prefix.compare("misc") == 0) {
            auto fs = cmrc::misc::get_filesystem();
            auto cfgMisc = fs.open("misc/" + fileName);
            int fd = open(filePath.c_str(), O_RDWR | O_CREAT,
                          (fileName.compare("udhcpc.script") == 0) ? 0770 : 0660);
            if (fd >= 0) {
                int r = write(fd, cfgMisc.cbegin(), cfgMisc.size());
                close(fd);
            }
        }
    }
}

void Config::PeelFile(const string& fileName) {
    string fullPath = CurrentDir() + "/Config";
    if (access(fullPath.c_str(), F_OK) != 0) {
        mkdir(fullPath.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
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
        auto cfgYaml = fs.open("toml/" + fileName);
        int fd = open(fullPath.c_str(), O_RDWR | O_CREAT, 0660);
        if (fd >= 0) {
            int r = write(fd, cfgYaml.cbegin(), cfgYaml.size());
            close(fd);
            system("sync");
        }
    }
}
void Config::FileChange() {
    std::unique_lock<mutex> lk(mtxFile);
    fileChanged = true;
}
void Config::Save() {
    std::unique_lock<mutex> lk(mtxFile);
    if (fileChanged) {
        std::ofstream fout(fullPath);

        fout << tableToml;
        fileChanged = false;
    }
}

}  // namespace XbatConfig