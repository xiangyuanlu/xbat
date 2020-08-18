//
// Created by wuzhixi on 2020/3/6.
//

#ifndef XBAT_SOC_PARAM_H
#define XBAT_SOC_PARAM_H

#include <list>
#include <mutex>
#include "../../xbat_define.h"
#include "lib/excel/excel_reader.h"
#include "../../common/string_util.h"

using namespace std;
const string SOC_MIN = "min";
const string SOC_HR = "hr";
const string SOC_V = "V";

struct SocParam{
    string T;//时率
    float V;//截止电压
    float I;//对应电流
    float k;//温度系数
    SocParam() {
        V = I = k = 0;
    }

    bool getTimeInfo(float &fT, E_TIME_UNIT &tUnit) {
        if (T.length() == 0) {
            return false;
        }

        if (ContainString(T, SOC_HR)) {
            tUnit = TIME_H;
            fT = ToFloat(T);
            return true;
        }

        if (ContainString(T, SOC_MIN)) {
            tUnit = TIME_M;
            fT = ToFloat(T);
            return true;
        }

        return false;
    }

};

class SocParamAnalysis {
public:

    SocParamAnalysis(string fpath);
    ~SocParamAnalysis();
    float CountAllVol(float vol_std, float i_load, float env_t);
    bool GetParseResult(string &error);
    float GetStopV(float i_load);
    int GetDischargeTime();

private:
    void ParseExl();
    void ParseI(xbrother::excel::ExcelSheet *i_sheet);
    void ParseV(xbrother::excel::ExcelSheet *v_sheet);
    void ParseT(xbrother::excel::ExcelSheet *t_sheet);

    string m_socFile;
    list<SocParam> m_socParam;
    bool m_parseResult;//文件解析结果
    string error_info;//解析错误原因
    float m_k_small_1hr;//时率小于1hr温度系数
    float m_k_large_1hr;//时率大于等于1hr，小于10hr温度系数
    float m_k_large_10hr;//时率大于10hr温度系数
    int m_dischargeTime;
};

#endif //XBAT_SOC_PARAM_H
