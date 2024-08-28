#include "db.h"
#include "sqlite_util.h"
#include <unistd.h>
#include <iostream>
#include <ConfigXbus.h>
#include <ConfigNorth.h>
#include <ConfigSystem.h>
#include <ConfigGroup.h>
#include <ConfigGlobal.h>
#include <list>

#include "../../Bat/include/XbatDefine.h"
using namespace SQLite;
using namespace std;
using namespace Xbat::Config;

//测试方式：空配置数据库、有数据的数据库、确认B032后各版本数据库修改
Database *m_db = nullptr;

//group.toml
void ReadDbConfigToGroup() {
    try {
        Statement query(*m_db, "SELECT * FROM GroupInfo");
        while (query.executeStep()) {
            GroupInfo info;
            int groupId = query.getColumn(0);//组号
            int i_port_index = 0;
            list<int> iSensorList;

            int v_port_index = 0;
            int v_index = 0;

            list<tuple<int, int, int>> portBatList;
            //获取参数
            info.brand = query.getColumn(1).getString();//电池品牌
            info.model = query.getColumn(2).getString();//型号 NP-12-100
            info.std_vol = query.getColumn(3).getDouble();//标称电压
            info.std_fc_vol = query.getColumn(4).getDouble();//浮充电压
            info.std_cap = query.getColumn(5).getDouble();//标称容量
            info.cur_range = query.getColumn(6).getDouble();//电流量程
            info.ir_bm = query.getColumn(7).getDouble();//内阻基准
            info.load_cur = query.getColumn(8).getDouble();//预估负载电流
            info.vol_range = query.getColumn(13).getDouble();//电压量程

            //解析组电流模块数据
            int iIPortIndex = query.getColumn(9).getDouble();//电流模块使用的端口号
            int iI_Index = query.getColumn(10).getDouble();//电流模块使用的地址
            for (int i = 0; i < 4; i++) {
                int tIndex = (iI_Index >> (i * 4)) & 0x0F;
                if (tIndex != 0) {
                    int tPort = (iIPortIndex >> (i * 4)) & 0x0F;
                    if (tPort >= 0 && tPort < XBAT_MAX_XBUS_NUM) {
                        i_port_index = tPort;
                        iSensorList.push_back(tIndex);
                    }
                }
            }

            int iVPortIndex = query.getColumn(11).getDouble();//电压模块使用的端口号
            int iV_Index = query.getColumn(12).getDouble();//电压模块使用的地址
            for (int i = 0; i < 4; i++) {
                int tIndex = (iV_Index >> (i * 4)) & 0x0F;
                if (tIndex != 0) {
                    int tPort = (iVPortIndex >> (i * 4)) & 0x0F;
                    if (tPort >= 0 && tPort < XBAT_MAX_XBUS_NUM) {
                        v_port_index = tPort;
                        v_index = tIndex;
                    }
                }
            }

            //获取电池列表
            for (int portIndex = 0; portIndex < XBAT_MAX_XBUS_NUM; portIndex++) {
                try {
                    Statement query1(*m_db, "SELECT * FROM PortRInfo WHERE iPortIndex=" + to_string(portIndex) + " AND iGroupIndex=" + to_string(groupId) + " AND bOccupied=1 ORDER BY iRIndex ASC");
                    int start_addr = -1;
                    int size = 0;
                    while (query1.executeStep()) {
                        if (start_addr < 0) {
                            start_addr = query1.getColumn(1);
                        }
                        size++;
                    }
                    if (start_addr > 0) {
                        portBatList.push_back({portIndex, start_addr, size});
                    }
                } catch (exception &e) {
                    cout<<"TablePortRInfo GetListByPortAndGroup error:"<<e.what()<<endl;
                }
            }

            string filePath = "/xbrother/app/xbat/config/groupDisChargeParam/Group_" + to_string(groupId) + ".xlsx";
            if (info.load_cur > 0 && access(filePath.c_str(), F_OK) == 0 && info.std_vol > 0) {
                string paramFileDir = ConfigGlobal::GetInstance().GetGroupParamFilePath();
                paramFileDir += "Group" + to_string(groupId) + ".xlsx";

                string cmd = "mv " + filePath + " " + paramFileDir;
                system(cmd.c_str());
                info.soc_file = paramFileDir;
            } else {
                info.soc_file = "";
            }

            auto& configGroup = ConfigGroup::GetInstance();
            configGroup.AddGroup(groupId);
            configGroup.SetGroupInfo(groupId, info);

            //添加电流模块
            for (auto iAddr : iSensorList) {
                configGroup.AddGroupISensor(groupId, i_port_index, iAddr);
            }

            //添加电压模块
            if (v_index > 0) {
                configGroup.AddGroupVSensor(groupId, v_port_index, v_index);
            }

            //添加内阻模块
            int batIndx = 1;
            for (auto listItem : portBatList) {
                auto[port, start_addr, size] = listItem;
                for (int j = start_addr; j < start_addr + size; j++) {
                    configGroup.AddGroupBattery(groupId, port, j);
                    try {
                        Statement queryBat(*m_db, "SELECT * FROM RModInfo WHERE iGroupIndex=" + to_string(groupId) + " AND iBatIndex=" + to_string(batIndx));
                        while (queryBat.executeStep()) {
                            float fR = queryBat.getColumn(3).getDouble();
                            float fAllVolume = queryBat.getColumn(4).getDouble();
                            int iAllDischargeTime = queryBat.getColumn(5);
                            if (fR > 0) {
                                configGroup.SetRSensorRValue(groupId, batIndx-1, fR);
                            }
                            if (fAllVolume > 0) {
                                configGroup.SetRSensorDischargeInfo(groupId, batIndx-1, fAllVolume, iAllDischargeTime);
                            }
                            batIndx++;
                            // break;
                        }
                    } catch (exception &e) {
                        cout<<"TableRModInfo GetRByGroupAndIndex error:"<< e.what()<<endl;
                    }
                }
            }

            try {
                Statement query2(*m_db, "SELECT * FROM GroupParam WHERE iGroupIndex=" + to_string(groupId));
                while (query2.executeStep()) {
                    GroupParam groupParam;

                    groupParam.r_cycle = query2.getColumn(1);
                    groupParam.r_time = query2.getColumn(2);
                    groupParam.r_last_time = query2.getColumn(3);
                    groupParam.r_next_time = query2.getColumn(4);
                    groupParam.c_cur = query2.getColumn(5).getDouble();
                    groupParam.dc_cur = 0-groupParam.c_cur;
                    groupParam.fc_cycle = query2.getColumn(6);
                    groupParam.c_cycle = 3;
                    groupParam.dc_cycle = 3;
                    groupParam.try_cnt = query2.getColumn(7);

                    configGroup.SetGroupParam(groupId, groupParam);
                }
            } catch (exception &e) {
                cout<<"TableGroupParam Get error:"<< e.what()<<endl;
            }

            try {
                Statement query3(*m_db, "SELECT * FROM Threshold WHERE iGroupIndex=" + to_string(groupId));
                if (query3.executeStep()) {
                    GroupThreshold threshold;
                    threshold.max_vol = query3.getColumn(1).getDouble();
                    threshold.min_vol = query3.getColumn(2).getDouble();
                    threshold.max_fc_vol = query3.getColumn(3).getDouble();
                    threshold.min_fc_vol = query3.getColumn(4).getDouble();
                    threshold.max_c_vol = query3.getColumn(5).getDouble();
                    threshold.min_dc_vol = query3.getColumn(6).getDouble();
                    threshold.max_equ_vol = query3.getColumn(7).getDouble();
                    threshold.max_temp = query3.getColumn(8).getDouble();
                    threshold.min_temp = query3.getColumn(9).getDouble();
                    threshold.max_c_cur = query3.getColumn(10).getDouble();
                    threshold.max_dc_cur = query3.getColumn(11).getDouble();
                    threshold.max_rc_ir = query3.getColumn(12).getDouble();
                    threshold.max_equ_ir = query3.getColumn(13).getDouble();
                    configGroup.SetGroupThreshold(groupId, threshold);
                }
            } catch (exception &e) {
                cout<<"TableThreshold Get error:"<< e.what()<<endl;
            }

            configGroup.FileChange();
            configGroup.Save();
        }
    } catch (exception &e) {
        cout<<"GroupInfo Get error:"<< e.what()<<endl;
    }
}

//xbus.toml
void ReadDbConfigToXbus() {
    //通过xbusInfo表读取波特率
    auto &xbusConfig = ConfigXbus::GetInstance();
    string model = "";
    int xbus[4] = {1200, 1200, 1200, 1200};
    int protocol = 2;
    try {
        Statement query(*m_db, "SELECT * FROM xbusInfo");
        if (query.executeStep()) {
            model = query.getColumn(1).getString();
            xbus[0] = query.getColumn(2);
            xbus[1] = query.getColumn(3);
            xbus[2] = query.getColumn(4);
            xbus[3] = query.getColumn(5);
        }
        if (model.length() == 1) {
            protocol = atoi(model.c_str());
        }
    } catch (exception &e) {
        cout<<"TableXbusInfo Get error:"<< e.what()<<endl;
    }
    for (int i=0; i<4; i++) {
        xbusConfig.SetProtocol(i, protocol);
        xbusConfig.SetBaudrate(i, xbus[i]);
    }
    xbusConfig.FileChange();
    xbusConfig.Save();
    //通过PortRInfo/PortIInfo读取模块数量
    try {
        for (int i=0; i<4; i++) {
            int rNum = 0;
            Statement query1(*m_db, "SELECT * FROM PortRInfo WHERE iPortIndex=" + to_string(i));
            while (query1.executeStep()) {
                rNum++;
            }

            int iNum = 0;
            Statement query2(*m_db, "SELECT * FROM PortIInfo WHERE iPortIndex=" + to_string(i));
            while (query2.executeStep()) {
                iNum++;
            }

            int vNum = 0;
            Statement query3(*m_db, "SELECT * FROM PortIInfo WHERE iPortIndex=" + to_string(i+10));
            while (query3.executeStep()) {
                vNum++;
            }
            xbusConfig.SetSeneorCount(i, rNum, iNum, vNum);
            xbusConfig.FileChange();
            xbusConfig.Save();
        }
    } catch (exception &e) {
        cout<<"PortRInfo or PortIInfo error:"<< e.what()<<endl;
    }
}

//north.toml
void ReadDbConfigToNorth() {
    int iProtocol = 1;
    try {
        Statement query(*m_db, "SELECT * FROM northInterface");
        if (query.executeStep()) {
            iProtocol = query.getColumn(0);
        }
    } catch (exception &e) {
        cout<<"PortRInfo or PortIInfo error:"<< e.what()<<endl;
    }

    auto &nConfig = ConfigNorth::GetInstance();
    if (iProtocol == 1) {
        int port = 502;
        try {
            Statement query(*m_db, "SELECT * FROM northModbusTcp");
            if (query.executeStep()) {
                port = query.getColumn(0);
            }
            nConfig.SetCurProtocol(N_Modbus_TCP);
            nConfig.SetModbusTcpInfo(port);
        } catch (exception &e) {
            cout<<"northModbusTcp Get error:"<< e.what() <<endl;
        }
    } else if (iProtocol == 2) {
        int baudrate = 9600;
        int slave_addr = 1;
        try {
            Statement query(*m_db, "SELECT * FROM northModbusRtu");
            if (query.executeStep()) {
                baudrate = query.getColumn(0);
                slave_addr = query.getColumn(3);
            }
        } catch (exception &e) {
            cout<<"TableModbusRtu Get error:"<< e.what() <<endl;
        }
        nConfig.SetCurProtocol(N_Modbus_RTU);
        nConfig.SetModbusRtuInfo(slave_addr, baudrate);
    } else {
        int port = 161;
        string snmp_read = "";
        string snmp_write = "";
        try {
            Statement query(*m_db, "SELECT * FROM northSnmp");
            if (query.executeStep()) {
                port = query.getColumn(1);
                snmp_read = query.getColumn(2).getString();
                snmp_write = query.getColumn(3).getString();
            }
        } catch (exception &e) {
            cout<<"TableSnmp Get error:"<< e.what() <<endl;
        }
        nConfig.SetCurProtocol(N_SNMP);
        nConfig.SetSnmpInfo(port, snmp_write, snmp_read);
    }
    nConfig.FileChange();
    nConfig.Save();
}

//system.toml
void ReadDbConfigToSystem() {
    try {
        Statement query(*m_db, "SELECT * FROM ThresholdEnv");
        if (query.executeStep()) {
            double fTEnvMin = query.getColumn(1).getDouble();
            double fTEnvMax = query.getColumn(2).getDouble();
            int iRelay = query.getColumn(3);
            ConfigSystem::GetInstance().SetRelayConfig(iRelay);
            ConfigSystem::GetInstance().SetTempThreshold(fTEnvMax, fTEnvMin);
        }
    } catch (exception &e) {
        cout<<"TableThresholdEnv Get error:"<< e.what() <<endl;
    }

    try {
        Statement query(*m_db, "SELECT * FROM whiteList");
        while (query.executeStep()) {
            string start_ip = query.getColumn(1).getString();
            string end_ip = query.getColumn(2).getString();
            ConfigSystem::GetInstance().AddWhiteList(start_ip, end_ip);
        }
    } catch (exception &e) {
        cout<<"TableWhiteList GetList error:"<< e.what() <<endl;
    }
}

void ReadDbToToml() {
    string dbPath = ConfigXbus::GetInstance().CurrentDir() + "/xbatConfig.db";

    if (access(dbPath.c_str(), F_OK) == 0) {
        m_db = new Database(dbPath, OPEN_READWRITE);
    } else {
        return;
    }
    ReadDbConfigToXbus();
    ReadDbConfigToNorth();
    ReadDbConfigToSystem();
    ReadDbConfigToGroup();
}
