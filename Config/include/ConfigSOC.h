#pragma once

#include <Config.h>
#include <list>
#include <OpenXLSX.hpp>

namespace Xbat {
namespace Config {

class SocParam{
public:
    string T;//时率
    float V;//截止电压
    float I;//对应电流
    float k;//温度系数
    SocParam() {
        V = I = k = 0;
        T = "";
    }

    bool getTimeInfo(float &fT, int &tUnit) {
        if (T.length() == 0) {
            return false;
        }

        if (T.find("hr") != string::npos) {
            tUnit = 0;
            fT = atof(T.c_str());
            return true;
        }

        if (T.find("min") != string::npos) {
            tUnit = 1;
            fT = atof(T.c_str());
            return true;
        }

        return false;
    }

};

class ConfigSOC {
public:

    ConfigSOC(string fpath);

    ~ConfigSOC();

    float CountAllVol(float vol_std, float i_load, float env_t);

    bool GetParseResult(string &error);

    float GetStopV(float i_load);

    int GetDischargeTime();

    float CountAllVolV1(float vol_std, float i_load, float env_t);

private:
    void ParseExl();

    void ParseI(OpenXLSX::XLDocument &doc);

    void ParseV(OpenXLSX::XLDocument &doc);

    void ParseT(OpenXLSX::XLDocument &doc);

    void ParseExlV1();

    void ParseIV1(OpenXLSX::XLDocument &doc);

    void ParseVV1(OpenXLSX::XLDocument &doc);

    void ParseTV1(OpenXLSX::XLDocument &doc);

    string m_socFile;
    list<SocParam> m_socParam;
    list<SocParam> m_socParamThres;
    list<SocParam> m_socParamV1;
    bool m_parseResult;//文件解析结果
    string error_info;//解析错误原因
    float m_k_small_1hr;//时率小于1hr温度系数
    float m_k_large_1hr;//时率大于等于1hr，小于10hr温度系数
    float m_k_large_10hr;//时率大于10hr温度系数
    int m_dischargeTime;
};
}
}
