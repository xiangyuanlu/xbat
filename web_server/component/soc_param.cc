#include "soc_param.h"


SocParamAnalysis::SocParamAnalysis(string fpath)
        : m_socFile(fpath) {
    m_parseResult = true;
    m_k_small_1hr = 0;//时率小于1hr温度系数
    m_k_large_1hr = 0;//时率大于等于1hr，小于10hr温度系数
    m_k_large_10hr = 0;//时率大于10hr温度系数
    m_dischargeTime = 0;
    ParseExl();
}

SocParamAnalysis::~SocParamAnalysis() {

}

//解析参数文档
void SocParamAnalysis::ParseExl() {
    xbrother::excel::ExcelReader excel_reader;
    if (!excel_reader.open(m_socFile.data())) {
        error_info = "Excel打开参数文档失败:" + m_socFile;
        m_parseResult = false;
        return;
    }
    string sheetTitle[] = {"电流数据表", "截止电压数据表", "温度系数表"};
    xbrother::excel::ExcelSheet *i_sheet, *v_sheet, *t_sheet;
    i_sheet = v_sheet = t_sheet = nullptr;
    for (int i = 0; i < 3; i++) {
        xbrother::excel::ExcelSheet *tempSheet = excel_reader.getSheet(sheetTitle[i].data());
        if (tempSheet == nullptr) {
            error_info = "Excel文档缺少sheet:" + sheetTitle[i];
            m_parseResult = false;
            delete i_sheet;
            delete v_sheet;
            delete t_sheet;
            excel_reader.close();
            return;
        }
        int row_count = tempSheet->getDimension().lastRow - 3;
        if (row_count <= 0) {
            error_info = sheetTitle[i] + "数据有误";
            m_parseResult = false;
            delete i_sheet;
            delete v_sheet;
            delete t_sheet;
            excel_reader.close();
            return;
        }
        switch (i) {
            case 0:
                i_sheet = tempSheet;
                break;
            case 1:
                v_sheet = tempSheet;
                break;
            case 2:
                t_sheet = tempSheet;
                break;
            default:
                break;
        }
    }

    //解析温度系数表
    ParseT(t_sheet);

    //解析截止电压数据表
    ParseV(v_sheet);

    //解析电流数据表
    ParseI(i_sheet);

    xbrother::excel::ExcelSheet *d_sheet = nullptr;
    d_sheet = excel_reader.getSheet("放电时间");
    if (d_sheet != nullptr) {
        const auto cell_time = d_sheet->getCell(1, 2);
        if (cell_time != nullptr) {
            string tempStr = cell_time->value;
            m_dischargeTime = DecStringToInt(tempStr);
        }
    }

    excel_reader.close();
}

void SocParamAnalysis::ParseI(xbrother::excel::ExcelSheet *i_sheet) {
    int row_count = i_sheet->getDimension().lastRow;
    int col_count = i_sheet->getDimension().lastRow;
    int title_row = 0;
    vector<float> vVct;
    for (int r = 2; r < row_count; r++) {
        const auto cell_title = i_sheet->getCell(r, 1);
        if (cell_title == nullptr) {
            if (title_row == 0) {
                continue;
            } else {
                break;
            }
        }
        if (cell_title->value.compare("F.V/Time") == 0) {
            title_row = r;
        }

        if (title_row > 0) {
            string delStr = "V";
            string tempStr = cell_title->value;
            tempStr = StripRight(tempStr, delStr);
            tempStr = tempStr.length() == 0 ? cell_title->value : tempStr;
            vVct.push_back(ToFloat(tempStr));
        }
    }
    if (title_row == 0) {
        m_parseResult = false;
        error_info = "电流数据表格式有误";
        return;
    }

    vector<string> timeVct;
    for (int l = 1; l < col_count; l++) {
        const auto cell_time = i_sheet->getCell(title_row, l);
        if (cell_time == nullptr) {
            continue;
        }
        string tempStr = cell_time->value;
        tempStr = StripRight(tempStr, " ");
        tempStr = tempStr.length() == 0 ? cell_time->value : tempStr;
        timeVct.push_back(tempStr);
    }

    list<SocParam>::iterator iter = m_socParam.begin();
    for (iter; iter != m_socParam.end(); iter++) {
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

        const auto cell_i = i_sheet->getCell(j + title_row, i + 1);
        if (cell_i == nullptr) {
            continue;
        }
        string iStr = cell_i->value;
        iter->I = ToFloat(iStr);
        if (iter->I <= 0.000001 || iter->I > 1000) {
            m_parseResult = false;
            char tempC[100];
            memset(tempC, 0, 100);
            //sprintf(tempC, "时率：%.1f 截止电压：%.2f 对应电流有误", iter->T, iter->V);
            error_info = "时率 截止电压 对应电流有误";//tempC;
        }
    }
}

void SocParamAnalysis::ParseV(xbrother::excel::ExcelSheet *v_sheet) {
    int row_count = v_sheet->getDimension().lastRow;
    for (int r = 3; r < row_count; r++) {
        const auto cell_time = v_sheet->getCell(r, 2);
        const auto cell_v = v_sheet->getCell(r, 3);

        if (cell_time == nullptr || cell_v == nullptr) {
            return;
        }

        SocParam param;
        param.T = cell_time->value;
        param.V = ToFloat(cell_v->value);
        if (param.V <= 0.000001) {
            m_parseResult = false;
            error_info = "截止电压数据表第" + to_string(r - 2) + "行电压有误";
            continue;
        }
        float fT;
        E_TIME_UNIT tUnit;
        if (param.getTimeInfo(fT, tUnit)) {
            if (tUnit == TIME_H) {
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

void SocParamAnalysis::ParseT(xbrother::excel::ExcelSheet *t_sheet) {
    //通过限制条件编辑，读取条件后温度系数
    int row_count = t_sheet->getDimension().lastRow;
    if (row_count - 3 < 0) {
        error_info = "温度系数有误";
        m_parseResult = false;
        return;
    }
    for (int r = 3; r <= row_count; r++) {
        const auto cell_k = t_sheet->getCell(r, 3);
        if (cell_k == nullptr) {
            return;
        }

        string kStr = cell_k->value;
        switch (r) {
            case 3:
                m_k_small_1hr = ToFloat(kStr);
                break;
            case 4:
                m_k_large_1hr = ToFloat(kStr);
                break;
            case 5:
                m_k_large_10hr = ToFloat(kStr);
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

bool SocParamAnalysis::GetParseResult(string &error) {
    error = error_info;
    return m_parseResult;
}

//计算总放电容量
float SocParamAnalysis::CountAllVol(float vol_std, float i_load, float env_t) {
    if (env_t <= 0.000001 || env_t > 100 || i_load <= 0.000001 || i_load > 10000) {
        return ERROR_DATA_VALUE;
    }

    //查找电流值拟合低点和高点
    SocParam lParam;
    SocParam hParam;
    SocParam mParam;
    list<SocParam>::iterator iter = m_socParam.begin();
    for (iter; iter != m_socParam.end(); iter++) {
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

    auto getFloatVol = [&](SocParam &param) {
        float fVol = -1;
        float fT;
        E_TIME_UNIT tUnit;
        if (param.getTimeInfo(fT, tUnit)) {
            if (tUnit == TIME_H) {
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
    E_TIME_UNIT tUnit;
    if (lParam.getTimeInfo(fT0, tUnit)) {
        if (tUnit != TIME_H) {
            fT0 = fT0 / 60;
        }
    }
    if (hParam.getTimeInfo(fT1, tUnit)) {
        if (tUnit != TIME_H) {
            fT1 = fT1 / 60;
        }
    }

    float fCe = 0;
    fCe = vol_std - ((lParam.I * fT0) - (hParam.I * fT1)) * (i_load - lParam.I) / (hParam.I - lParam.I);
    float fCe0 = fCe * (1 + lParam.k * (env_t - 25));
    return fCe0;
}

float SocParamAnalysis::GetStopV(float i_load) {
    //查找电流值拟合低点和高点
    SocParam lParam;
    SocParam hParam;
    SocParam mParam;
    list<SocParam>::iterator iter = m_socParam.begin();
    for (iter; iter != m_socParam.end(); iter++) {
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

int SocParamAnalysis::GetDischargeTime() {
    return m_dischargeTime;
}

