#include "Exec.h"

#include <array>
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <UtilTime.h>

namespace Xbat {
namespace Util {

string Exec::Run(const string &command) {
    string cmd = command;
    if(0 == access("/proc/net/can",F_OK)){
          cmd = "sudo " + command;
    }
    std::array<char, 128> buffer;
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"),
                                                  pclose);
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}



std::string Exec::RunRet(const string &command){
    string cmd = command;
    if(0 == access("/proc/net/can",F_OK)){
          cmd = "sudo " + command;
    }

    string ret = cmd + " run Error";
    char buffer[512];

    FILE *pipe = popen(cmd.c_str(), "r");

    if(!pipe){
        return ret;
    }
    ret = "";
    while (!feof(pipe)){
        if(NULL != fgets(buffer, 128, pipe)){
            ret += std::string(buffer);
        }
    }
    pclose(pipe);

    return ret;
}


}
}
