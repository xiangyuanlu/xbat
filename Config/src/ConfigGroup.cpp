#include <ConfigGroup.h>

namespace Xbat {
namespace Config {

ConfigGroup::ConfigGroup() {
    PeelFile("group.toml");
    fullPath = CurrentDir() + "/Config/group.toml";
    tableToml = toml::parse_file(fullPath);
}

ConfigGroup::~ConfigGroup() {}

ConfigGroup &ConfigGroup::GetInstance() {
    static ConfigGroup cfgGroup;
    return cfgGroup;
}

GroupInfo ConfigGroup::GetGroupInfo(int index) {
    GroupInfo groupInfo;
    return groupInfo;
}

GroupParam ConfigGroup::GetGroupParam(int index) {
    GroupParam groupParam;
    return groupParam;
}

GroupThreshold ConfigGroup::GetGroupThreshold(int index) {
    GroupThreshold groupThreshold;
    return groupThreshold;
}

int ConfigGroup::SetGroupInfo(int index, GroupInfo *data) {
    return 0;
}

int ConfigGroup::SetGroupParam(int index, GroupParam *data) {
    return 0;

}

int ConfigGroup::SetGroupThreshold(int index, GroupThreshold *data) {
    return 0;

}

int ConfigGroup::UpdateGroupBattery(int index) {
    return 0;

}

int ConfigGroup::AddGroup(int index) {
    return 0;

}

int ConfigGroup::DelGroup(int index) {
    return 0;

}

int ConfigGroup::GetGroupIndex(int index) {
    return -1;
}

int ConfigGroup::GetGroupBatNum(int group) {
    return 0;
}

tuple<int, int, float > ConfigGroup::GetGroupBattery(int group, int index) {
    return {0 , 0, 0.0};
}

int ConfigGroup::GetGroupISensorNum(int group) {
    return 0;
}

tuple<int, int> ConfigGroup::GetGroupISensor(int group, int index) {
    return {0 , 0};
}

int ConfigGroup::GetGroupVSensorNum(int group) {
    return 0;
}

tuple<int, int> ConfigGroup::GetGroupVSensor(int group, int index) {
    return {0 , 0};

}

}
}