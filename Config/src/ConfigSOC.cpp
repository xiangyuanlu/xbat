#include <ConfigSOC.h>
#include <spdlog/spdlog.h>

namespace Xbat {
namespace Config {

string StripRight(const string &srcStr, const string &delStr) {
    if (srcStr.size() < delStr.size() ||
    srcStr.compare(srcStr.size() - delStr.size(), delStr.size(), delStr) != 0) {
        return srcStr;
    }

    int pos = srcStr.rfind(delStr);
    string result = srcStr.substr(0, pos);
    return result;
}

ConfigSOC::ConfigSOC(string fpath) {
    SPDLOG_DEBUG("soc_param soc_file:{0}", fpath);
    m_socFile = fpath;
    m_parseResult = true;
    m_k_small_1hr = 0;//时率小于1hr温度系数
    m_k_large_1hr = 0;//时率大于等于1hr，小于10hr温度系数
    m_k_large_10hr = 0;//时率大于10hr温度系数
    m_dischargeTime = 0;
    error_info = "";
    ParseExl();
    ParseExlV1();
}

ConfigSOC::~ConfigSOC() {}


//解析参数文档
void ConfigSOC::ParseExl() {
    try {
        OpenXLSX::XLDocument doc;
        doc.open(m_socFile);
        do {
            string sheetTitle[] = {"电流数据表", "截止电压数据表", "温度系数表"};
            for (int i = 0; i < 3; i++) {
                if (!doc.workbook().sheetExists(sheetTitle[i])) {
                    error_info = "Excel文档缺少sheet:" + sheetTitle[i];
                    m_parseResult = false;
                    break;
                }
            }
            if (!m_parseResult) break;
            for (int i = 0; i < 3; i++) {
                if (doc.workbook().worksheet(sheetTitle[i]).rowCount() <= 3) {
                    error_info = sheetTitle[i] + "数据有误";
                    m_parseResult = false;
                    break;
                }
            }
            if (!m_parseResult) break;

            //解析温度系数表
            ParseT(doc);

            //解析截止电压数据表
            ParseV(doc);

            //解析电流数据表
            ParseI(doc);

            if (doc.workbook().sheetExists("放电时间")) {
                auto cell = doc.workbook().worksheet("放电时间").cell(OpenXLSX::XLCellReference(0, "B"));
                if (cell.value().type() == OpenXLSX::XLValueType::Empty) {
                    break;
                }
                auto tempStr = cell.value().getString();
                m_dischargeTime = atoi(tempStr.c_str());
            }
        } while (false);

        doc.close();
    } catch (const std::exception ex) {
        error_info = "Excel打开参数文档失败:" + m_socFile;
        m_parseResult = false;
        return;
    }

}

void ConfigSOC::ParseI(OpenXLSX::XLDocument &doc) {
    auto i_sheet = doc.workbook().worksheet("电流数据表");

    int row_count = i_sheet.rowCount();
    int title_row = 0;
    vector<float> vVct;
    for (int r = 2; r < row_count; r++) {
        auto cell_title = i_sheet.cell(r, 1);//i_sheet->getCell(r, 1);
        if (cell_title.value().type() == OpenXLSX::XLValueType::Empty) {
            if (title_row == 0) {
                continue;
            } else {
                break;
            }
        }

        string valueStr = cell_title.value().getString();
        if (valueStr.compare("F.V/Time") == 0) {
            title_row = r;
            continue;
        }

        if (title_row > 0) {
            string delStr = "V";
            string tempStr = valueStr;
            tempStr = StripRight(tempStr, delStr);
            tempStr = tempStr.length() == 0 ? valueStr : tempStr;
            vVct.push_back(atof(tempStr.c_str()));
        }
    }
    if (title_row == 0) {
        m_parseResult = false;
        error_info = "电流数据表格式有误";
        return;
    }

    int col_count = i_sheet.row(title_row).cellCount();
    vector<string> timeVct;
    for (int l = 2; l < col_count; l++) {
        auto cell_time = i_sheet.cell(title_row, l);
        if (cell_time.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }

        string tempStr = cell_time.value().getString();
        tempStr = StripRight(tempStr, " ");
        tempStr = tempStr.length() == 0 ? cell_time.value().getString() : tempStr;
        timeVct.push_back(tempStr);
    }

    list<SocParam>::iterator iter = m_socParam.begin();
    for (; iter != m_socParam.end(); iter++) {
        int i = 0, j = 0;
        bool isFind = false;
        for (; i < timeVct.size(); i++) {
            if (iter->T.compare(timeVct[i]) == 0) {
                isFind = true;
                break;
            }
        }

        if (!isFind) {
            continue;
        }
        isFind = false;

        for (; j < vVct.size(); j++) {
            if (fabs(iter->V - vVct[j]) <= 0.000001) {
                isFind = true;
                break;
            }
        }

        if (!isFind) {
            continue;
        }

        // auto cell_i = i_sheet.cell(j + title_row, i + 1);
        //i in vec start at 0
        auto cell_i = i_sheet.cell(j + title_row + 1, i + 1 + 1);
        if (cell_i.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }
        string iStr = cell_i.value().getString();
        iter->I = atof(iStr.c_str());
        if (iter->I <= 0.000001 || iter->I > 1000) {
            m_parseResult = false;
            char tempC[100];
            memset(tempC, 0, 100);
            sprintf(tempC, "时率：%s 截止电压：%.2f 对应电流有误", iter->T.c_str(), iter->V);
            error_info = tempC;
        }
    }
    list<SocParam>::iterator itt = m_socParam.begin();
    for (; itt != m_socParam.end(); itt++) {
        SPDLOG_DEBUG("soc_param v_stop t:{0}  v:{1}  i:{2}  k:{3}", itt->T, itt->V, itt->I, itt->k);
    }
}

void ConfigSOC::ParseV(OpenXLSX::XLDocument &doc) {
    auto v_sheet = doc.workbook().worksheet("截止电压数据表");
    int row_count = v_sheet.rowCount();
    for (int r = 3; r < row_count; r++) {
        auto cell_time = v_sheet.cell(r, 2);
        auto cell_v = v_sheet.cell(r, 3);

        if (cell_time.value().type() == OpenXLSX::XLValueType::Empty ||
        cell_v.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }

        SocParam param;
        param.T = cell_time.value().getString();
        param.V = atof(cell_v.value().getString().c_str());
        if (param.V <= 0.000001) {
            m_parseResult = false;
            error_info = "截止电压数据表第" + to_string(r - 2) + "行电压有误";
            continue;
        }
        float fT;
        int tUnit;
        if (param.getTimeInfo(fT, tUnit)) {
            if (tUnit == 0) {
                fT *= 60;
            }
            if (fT < 60) {
                param.k = m_k_small_1hr;
            } else if (fT >= 60 && fT < 600) {
                param.k = m_k_large_1hr;
            } else {
                param.k = m_k_large_10hr;
            }
            m_socParam.push_back(param);
        } else {
            m_parseResult = false;
            error_info = "截止电压数据表第" + to_string(r - 2) + "行时率格式有误";
        }

    }

    if (m_socParam.size() == 0) {
        error_info = "截止电压数据有误";
        m_parseResult = false;
    }
}

void ConfigSOC::ParseT(OpenXLSX::XLDocument &doc) {
    //通过限制条件编辑，读取条件后温度系数
    auto t_sheet = doc.workbook().worksheet("温度系数表");
    int row_count = t_sheet.rowCount();
    if (row_count - 3 < 0) {
        error_info = "温度系数有误";
        m_parseResult = false;
        return;
    }
    for (int r = 3; r <= row_count; r++) {
        auto cell_k = t_sheet.cell(r, 3);
        if (cell_k.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }

        string kStr = cell_k.value().getString();
        switch (r) {
            case 3:
                m_k_small_1hr = atof(kStr.c_str());
                break;
            case 4:
                m_k_large_1hr = atof(kStr.c_str());
                break;
            case 5:
                m_k_large_10hr = atof(kStr.c_str());
                break;
            default:
                return;
        }
    }
    if (m_k_small_1hr <= 0.000001 || m_k_large_1hr <= 0.000001 || m_k_large_10hr <= 0.000001) {
        m_parseResult = false;
        error_info = "温度系数有误";
    }
}


void ConfigSOC::ParseExlV1() {
    try {
        OpenXLSX::XLDocument doc;
        doc.open(m_socFile);
        do {
            string sheetTitle[] = {"电流数据表", "截止电压数据表", "温度系数表"};
            for (int i = 0; i < 3; i++) {
                if (!doc.workbook().sheetExists(sheetTitle[i])) {
                    error_info = "Excel文档缺少sheet:" + sheetTitle[i];
                    m_parseResult = false;
                    break;
                }
            }
            if (!m_parseResult) break;
            for (int i = 0; i < 3; i++) {
                if (doc.workbook().worksheet(sheetTitle[i]).rowCount() <= 3) {
                    error_info = sheetTitle[i] + "数据有误";
                    m_parseResult = false;
                    break;
                }
            }
            if (!m_parseResult) break;

            //解析温度系数表
            ParseTV1(doc);

            //解析截止电压数据表
            ParseVV1(doc);

            //解析电流数据表
            ParseIV1(doc);

            if (doc.workbook().sheetExists("放电时间")) {
                auto cell = doc.workbook().worksheet("放电时间").cell(OpenXLSX::XLCellReference(0, "B"));
                if (cell.value().type() == OpenXLSX::XLValueType::Empty) {
                    break;
                }
                auto tempStr = cell.value().getString();
                m_dischargeTime = atoi(tempStr.c_str());
            }
        } while (false);

        doc.close();
    } catch (const std::exception ex) {
        error_info = "Excel打开参数文档失败:" + m_socFile;
        m_parseResult = false;
        return;
    }

}

void ConfigSOC::ParseIV1(OpenXLSX::XLDocument &doc) {
    auto i_sheet = doc.workbook().worksheet("电流数据表");

    int row_count = i_sheet.rowCount();
    int title_row = 0;
    vector<float> vVct;
    for (int r = 2; r < row_count; r++) {
        auto cell_title = i_sheet.cell(r, 1);//i_sheet->getCell(r, 1);
        if (cell_title.value().type() == OpenXLSX::XLValueType::Empty) {
            if (title_row == 0) {
                continue;
            } else {
                break;
            }
        }

        string valueStr = cell_title.value().getString();
        if (valueStr.compare("F.V/Time") == 0) {
            title_row = r;
            continue;
        }

        if (title_row > 0) {
            string delStr = "V";
            string tempStr = valueStr;
            tempStr = StripRight(tempStr, delStr);
            tempStr = tempStr.length() == 0 ? valueStr : tempStr;
            vVct.push_back(atof(tempStr.c_str()));
        }
    }
    if (title_row == 0) {
        m_parseResult = false;
        error_info = "电流数据表格式有误";
        return;
    }

    int col_count = i_sheet.row(title_row).cellCount();
    vector<string> timeVct;
    for (int l = 2; l < col_count; l++) {
        auto cell_time = i_sheet.cell(title_row, l);
        if (cell_time.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }

        string tempStr = cell_time.value().getString();
        tempStr = StripRight(tempStr, " ");
        tempStr = tempStr.length() == 0 ? cell_time.value().getString() : tempStr;
        timeVct.push_back(tempStr);
    }

    list<SocParam>::iterator iter = m_socParamThres.begin();


    for (; iter != m_socParamThres.end(); iter++) {
        int i = 0, j = 0;
        bool isFind = false;
        for (; i < timeVct.size(); i++) {
            if (iter->T.compare(timeVct[i]) == 0) {
                isFind = true;
                break;
            }
        }

        if (!isFind) {
            continue;
        }
        for (; j < vVct.size(); j++) {
            if ((iter->V < vVct[j]) || (fabs(iter->V - vVct[j]) <= 0.000001)) {
                auto cell_i = i_sheet.cell(j + title_row + 1, i + 1 + 1);
                if (cell_i.value().type() == OpenXLSX::XLValueType::Empty) {
                    continue;
                }
                string iStr = cell_i.value().getString();
                iter->I = atof(iStr.c_str());
                if (iter->I <= 0.000001 || iter->I > 1000) {
                    m_parseResult = false;
                    char tempC[100];
                    memset(tempC, 0, 100);
                    sprintf(tempC, "时率：%s 截止电压：%.2f 对应电流有误", iter->T.c_str(), iter->V);
                    error_info = tempC;
                }
                float v_th = iter->V;
                iter->V = vVct[j];
                m_socParamV1.push_back(*iter);
                iter->V = v_th;
            }
        }
    }
    list<SocParam>::iterator itt = m_socParamV1.begin();
    for (; itt != m_socParamV1.end(); itt++) {
        SPDLOG_DEBUG("soc_param i_data t:{0}  v:{1}  i:{2}  k:{3}", itt->T, itt->V, itt->I, itt->k);
    }
}

void ConfigSOC::ParseVV1(OpenXLSX::XLDocument &doc) {
    auto v_sheet = doc.workbook().worksheet("截止电压数据表");
    int row_count = v_sheet.rowCount();

    for (int r = 3; r < row_count; r++) {
        auto cell_time = v_sheet.cell(r, 2);
        auto cell_v = v_sheet.cell(r, 3);

        if (cell_time.value().type() == OpenXLSX::XLValueType::Empty ||
        cell_v.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }

        SocParam param;
        param.T = cell_time.value().getString();
        param.V = atof(cell_v.value().getString().c_str());
        if (param.V <= 0.000001) {
            m_parseResult = false;
            error_info = "截止电压数据表第" + to_string(r - 2) + "行电压有误";
            continue;
        }
        float fT;
        int tUnit;
        if (param.getTimeInfo(fT, tUnit)) {
            if (tUnit == 0) {
                fT *= 60;
            }
            if (fT < 60) {
                param.k = m_k_small_1hr;
            } else if (fT >= 60 && fT < 600) {
                param.k = m_k_large_1hr;
            } else {
                param.k = m_k_large_10hr;
            }
            m_socParamThres.push_back(param);
        } else {
            m_parseResult = false;
            error_info = "截止电压数据表第" + to_string(r - 2) + "行时率格式有误";
        }

    }

    if (m_socParamThres.size() == 0) {
        error_info = "截止电压数据有误";
        m_parseResult = false;
    }
}

void ConfigSOC::ParseTV1(OpenXLSX::XLDocument &doc) {
    //通过限制条件编辑，读取条件后温度系数
    auto t_sheet = doc.workbook().worksheet("温度系数表");
    int row_count = t_sheet.rowCount();
    if (row_count - 3 < 0) {
        error_info = "温度系数有误";
        m_parseResult = false;
        return;
    }
    for (int r = 3; r <= row_count; r++) {
        auto cell_k = t_sheet.cell(r, 3);
        if (cell_k.value().type() == OpenXLSX::XLValueType::Empty) {
            continue;
        }

        string kStr = cell_k.value().getString();
        switch (r) {
            case 3:
                m_k_small_1hr = atof(kStr.c_str());
                break;
            case 4:
                m_k_large_1hr = atof(kStr.c_str());
                break;
            case 5:
                m_k_large_10hr = atof(kStr.c_str());
                break;
            default:
                return;
        }
    }
    if (m_k_small_1hr <= 0.000001 || m_k_large_1hr <= 0.000001 || m_k_large_10hr <= 0.000001) {
        m_parseResult = false;
        error_info = "温度系数有误";
    }
}


bool ConfigSOC::GetParseResult(string &error) {
    error = error_info;
    return m_parseResult;
}

//计算总放电容量
float ConfigSOC::CountAllVol(float vol_std, float i_load, float env_t) {
    if (env_t < -100 || env_t > 100 || i_load <= 0.000001 || i_load > 10000) {
        return 0;
    }

    //查找电流值拟合低点和高点
    SocParam lParam;
    SocParam hParam;
    SocParam mParam;

    list<SocParam>::iterator iter = m_socParam.begin();
    hParam = *iter;
    for (; iter != m_socParam.end(); iter++) {
        if (iter->I > i_load && iter->I < hParam.I) {
            hParam = *iter;
        }
        if (iter->I < i_load && iter->I > lParam.I) {
            lParam = *iter;
        }
        if (iter->I == i_load) {
            mParam = *iter;
            break;
        }
    }

    SPDLOG_DEBUG("soc_param lParam t:{0}  v:{1}  i:{2}  k:{3}", lParam.T, lParam.V, lParam.I, lParam.k);
    SPDLOG_DEBUG("soc_param mParam t:{0}  v:{1}  i:{2}  k:{3}", mParam.T, mParam.V, mParam.I, mParam.k);
    SPDLOG_DEBUG("soc_param hParam t:{0}  v:{1}  i:{2}  k:{3}", hParam.T, hParam.V, hParam.I, hParam.k);

    auto getFloatVol = [&](SocParam &param) {
        float fVol = -1;
        float fT;
        int tUnit;
        if (param.getTimeInfo(fT, tUnit)) {
            if (tUnit == 0) {
                fVol = param.I * fT * (1 + param.k * (env_t - 25));
            } else {
                fVol = param.I * fT * (1 + param.k * (env_t - 25)) / 60;
            }
        }
        return fVol;
    };

    if (mParam.I > 0.000001) {
        return getFloatVol(mParam);
    }

    if (lParam.I <= 0.000001) {
        return getFloatVol(hParam);
    }

    if (hParam.I <= 0.000001) {
        return getFloatVol(lParam);
    }

    float fT0, fT1;
    int tUnit;
    if (lParam.getTimeInfo(fT0, tUnit)) {
        if (tUnit != 0) {
            fT0 = fT0 / 60;
        }
    }
    if (hParam.getTimeInfo(fT1, tUnit)) {
        if (tUnit != 0) {
            fT1 = fT1 / 60;
        }
    }

    float fCe = 0;
    fCe = vol_std - ((lParam.I * fT0) - (hParam.I * fT1)) * (i_load - lParam.I) / (hParam.I - lParam.I);
    float fCe0 = fCe * (1 + lParam.k * (env_t - 25));
    return fCe0;
}

float ConfigSOC::CountAllVolV1(float vol_std, float i_load, float env_t) {
    if (env_t < -100 || env_t > 100 || i_load <= 0.000001 || i_load > 10000) {
        return 0;
    }

    //查找电流值拟合低点和高点
    SocParam lParam;
    SocParam hParam;
    SocParam mParam;

    list<SocParam>::iterator iter = m_socParamV1.begin();
    hParam = *iter;
    for (; iter != m_socParamV1.end(); iter++) {
        if (iter->I > i_load && iter->I < hParam.I) {
            hParam = *iter;
        }
        if (iter->I < i_load && iter->I > lParam.I) {
            lParam = *iter;
        }
        if (iter->I == i_load) {
            mParam = *iter;
            break;
        }
    }

    SPDLOG_INFO("soc_param lParam t:{0}  v:{1}  i:{2}  k:{3}", lParam.T, lParam.V, lParam.I, lParam.k);
    SPDLOG_INFO("soc_param mParam t:{0}  v:{1}  i:{2}  k:{3}", mParam.T, mParam.V, mParam.I, mParam.k);
    SPDLOG_INFO("soc_param hParam t:{0}  v:{1}  i:{2}  k:{3}", hParam.T, hParam.V, hParam.I, hParam.k);

    auto getFloatVol = [&](SocParam &param) {
        float fVol = -1;
        float fT;
        int tUnit;
        if (param.getTimeInfo(fT, tUnit)) {
            if (tUnit == 0) {
                fVol = param.I * fT * (1 + param.k * (env_t - 25));
            } else {
                fVol = param.I * fT * (1 + param.k * (env_t - 25)) / 60;
            }
        }
        return fVol;
    };

    if (mParam.I > 0.000001) {
        return getFloatVol(mParam);
    }

    if (lParam.I <= 0.000001) {
        return getFloatVol(hParam);
    }

    if (hParam.I <= 0.000001) {
        return getFloatVol(lParam);
    }

    float fT0, fT1;
    int tUnit;
    if (lParam.getTimeInfo(fT0, tUnit)) {
        if (tUnit != 0) {
            fT0 = fT0 / 60;
        }
    }
    if (hParam.getTimeInfo(fT1, tUnit)) {
        if (tUnit != 0) {
            fT1 = fT1 / 60;
        }
    }

    float fCe = 0;
    // fCe = vol_std - ((lParam.I * fT0) - (hParam.I * fT1)) * (i_load - lParam.I) / (hParam.I - lParam.I);
    fCe = hParam.I * fT1 + ((lParam.I * fT0) - (hParam.I * fT1)) * (i_load - lParam.I) / (hParam.I - lParam.I);

    float fCe0 = fCe * (1 + lParam.k * (env_t - 25));
    SPDLOG_INFO("soc fce:{0} ", fCe0);

    return fCe0;
}

float ConfigSOC::GetStopVV1(float i_load) {
    if (m_socParamV1.empty()) {
        return 0;
    }
    SocParam lParam;
    SocParam hParam;
    SocParam mParam;
    auto iter = m_socParamV1.begin();
    hParam = *iter;
    for (; iter != m_socParamV1.end(); iter++) {
        if (iter->I > i_load && iter->I < hParam.I) {
            hParam = *iter;
        }
        if (iter->I < i_load && iter->I > lParam.I) {
            lParam = *iter;
        }
        if (iter->I == i_load) {
            mParam = *iter;
            break;
        }
    }
    if (mParam.I > 0.000001f) return mParam.V;
    if (lParam.I <= 0.000001f) return hParam.V;
    if (hParam.I <= 0.000001f) return lParam.V;
    return hParam.V > lParam.V ? hParam.V : lParam.V;
}

float ConfigSOC::EstimateRemainVol(float vol_std, float i_load, float env_t,
                                   float v_cell_per_cell, float v_full_per_cell) {
    float C_total = CountAllVolV1(vol_std, i_load, env_t);
    if (C_total <= 0.00001f || i_load <= 0.000001f) {
        return 0;
    }

    float v_stop = GetStopVV1(i_load);
    if (v_stop <= 0.00001f) {
        v_stop = GetStopV(i_load);
    }

    float v_full = v_full_per_cell;
    if (v_full <= v_stop + 0.001f) {
        // 未传入有效满电压，回退到 SOC 表中最大电压
        v_full = 0;
        for (const auto& p : m_socParamV1) {
            if (p.V > v_full) {
                v_full = p.V;
            }
        }
        if (v_full <= v_stop + 0.001f) {
            v_full = v_stop + 0.25f;
        }
    }

    if (v_cell_per_cell <= v_stop + 1e-3f) {
        return 0;
    }
    if (v_cell_per_cell >= v_full - 1e-3f) {
        return C_total;
    }

    float denom = v_full - v_stop;
    if (denom <= 1e-6f) {
        return C_total * 0.5f;
    }
    float rem = (v_cell_per_cell - v_stop) / denom * C_total;
    if (rem < 0) rem = 0;
    if (rem > C_total) rem = C_total;
    return rem;
}

float ConfigSOC::GetStopV(float i_load) {
    //查找电流值拟合低点和高点
    SocParam lParam;
    SocParam hParam;
    SocParam mParam;
    list<SocParam>::iterator iter = m_socParam.begin();
    for (; iter != m_socParam.end(); iter++) {
        if (iter->I > i_load && iter->I < hParam.I) {
            hParam = *iter;
        }
        if (iter->I < i_load && iter->I > lParam.I) {
            lParam = *iter;
        }
        if (iter->I == i_load) {
            mParam = *iter;
            break;
        }
    }

    if (mParam.I > 0) {
        return mParam.V;
    }
    if (lParam.I == 0) {
        return hParam.V;
    }
    if (hParam.I == 0) {
        return lParam.V;
    }
    return hParam.V > lParam.V ? hParam.V : lParam.V;
}

int ConfigSOC::GetDischargeTime() {
    return m_dischargeTime;
}

}
}
