#include <cmdline/cmdline.h>
#include <glog/logging.h>

#include "version.h"
#include "web_server/web_server.h"
#include "bats/bat_manager.h"
#ifndef XBAT_X86
#include "display/XbmUI.h"
#endif
#include "config/config/XbusConfig.h"

using namespace std;
using namespace xbrother;

bool initLog(const CJsonObject &loggerObj) {
    //DEBUG=0,INFO=1,WARNING=2,ERROR=3,FATAL=4, 默认开启所有级别LOG，运行中由配置文件设置级别
    int level;
    string log_path("/tmp");
    bool b_console = false;
    int log_size = 1; //2MB
    int file_count = 2;//2个LOG
    int flush_ttl = 10;//10s刷一次

    loggerObj.Get("dir", log_path);
    loggerObj.Get("level", level);
    loggerObj.Get("stderr", b_console);
    loggerObj.Get("size", log_size);
    loggerObj.Get("count", file_count);

    if (file_count < 1) {
        file_count = 2;
    }
    loggerObj.Get("ttl", flush_ttl);
    if (flush_ttl < 1) {
        flush_ttl = 5;
    }

    ExecCmdWithoutResult("mkdir -p " + log_path);
    log::getLog().installLog(log_path, (log::logLevel)level, b_console, log_size, file_count, flush_ttl, "xbat");
    Infof("log init");
    return true;
}

void initConfigDir(CJsonObject &globalObj) {
    std::list<string> keys = globalObj.GetKeyList();
    for (string &key : keys) {
        if (StringStartWith(key, "dir")) {
            string dir;
            if (globalObj.Get(key, dir)) {
                mkdir(dir);
            }
        }
    }
}

string CurrentDir() {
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

int main(int argc, char** argv) {
    cmdline::parser p;

    p.add<string>("cfg", 'f', "config file path", false, "/xbrother/app/xbat/config/global/config.json");
    p.add("version", 'v', "show version");

    p.parse_check(argc, argv);
    if (p.exist("version")) {
        cout << XBAT_VERSION << endl;
        return 0;
    }
    XbusConfig::Inst();
    string configPath = p.get<string>("cfg");
    CJsonObject configObj;
    configObj.BindFile(configPath);
    CJsonObject loggerObj = configObj["logger"];
    CJsonObject globalObj = configObj["global"];
    CJsonObject serverObj = configObj["server"];
    initLog(loggerObj);
    google::InitGoogleLogging(argv[0]);

    initConfigDir(globalObj);
    XBatDb *pDbConfig = XBatDb::Inst(DB_CONFIG);
    pDbConfig->InitDb(globalObj("file_xbat_db_config"));
    XBatDb *pDbData = XBatDb::Inst(DB_DATA);
    pDbData->InitDb(globalObj("file_xbat_db_data"));
    BatManager *batManager = BatManager::Inst();
    int flashTimeout = 18000;
    int periodOnDischargeTime = 10;
    int periodOnOtherTime = 900;
    int data_limie = 100000;
    globalObj.Get("alarm_flash_timeout", flashTimeout);
    globalObj.Get("period_discharge_timeout", periodOnDischargeTime);
    globalObj.Get("period_other_timeout", periodOnOtherTime);
    globalObj.Get("history_data_limit", data_limie);
    batManager->SetFlashTimeout(flashTimeout, periodOnDischargeTime, periodOnOtherTime, data_limie);
    MultiBase base(2);
    int xbatPort = 80;
    serverObj.Get("port", xbatPort);
    XBatServer xbatServer(&base);
    xbatServer.ServerBind(configObj);

#ifndef XBAT_X86
    XbmUI *ui = new XbmUI();
    ui->Run();
#endif

    /*start north service*/
    int northTimeout = -1;
    globalObj.Get("north_timeout", northTimeout);
    string snmpConfigFile = globalObj("file_snmp_config");
    string modbusConfigFile = globalObj("file_modbus_config");
    NorthService *pNorth = NorthService::Inst();
    pNorth->SetSnmpConfigPath(snmpConfigFile);
    pNorth->SetModbusConfigPath(modbusConfigFile);
    pNorth->SetNorthTimeout(northTimeout);
    pNorth->Start();

    Signal::signal(SIGTERM, [&] {
        Infof("receive signal exit");
        base.exit();
    });
    base.loop();

    return 0;
}

