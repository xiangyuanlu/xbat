#pragma once
namespace Xbat {
namespace Transfer {
class Sensor {
    void MeasureV();

    void MeasureT();

    void MeasureR();

    void MeasureI();

    void MeasureGV();

    void MeasureVandT();

    void CaliV();

    void CaliT();

    void CaliR();

    void ResetSensor();//恢复出厂设置


    void GetSensor();//get data

//提交采集
};
}
}