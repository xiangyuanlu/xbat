#pragma once

#include <cinatra/nlohmann_json.hpp>

using json = nlohmann::json;
using namespace std;

namespace Xbat {

class G3000Manager {
public:
    static G3000Manager &GetInstance();

private:
    G3000Manager();

    ~G3000Manager();

    G3000Manager(const G3000Manager &) = delete;

    G3000Manager &operator=(const G3000Manager &) = delete;

public:
    tuple<float , float> GetTempThreshold();
    int SetTempThreshold(float t_max, float t_min);

    int GetRelayConfig();
    int SetRelayConfig(int relay);

    json GetSystemInfo();

    json GetSystemTimeInfo();
    int SetSystemTime(string time, int time_zone);
private:
    float tempMax_;
    float tempMin_;
    int relayConfig_;
    int relayStatus_;

};

}