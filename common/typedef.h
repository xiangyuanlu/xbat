#ifndef XWEB_TYPEDEF_H
#define XWEB_TYPEDEF_H

/*typedef.h
 * description：包含一些常用的头文件，定义非业务型的类型，可充分将common模块解耦成通用模块，适用于其他应用开发*/

#include <string.h>
#include <string>
#include <map>
#include <vector>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unordered_map>

using namespace std;

enum E_ERROR {
    ERROR_NONE = 0,

    ERROR_RESP_ERROR,
    ERROR_PARAM_ERROR,

    ERROR_COM_OPEN_FAIL,
    ERROR_COM_WRITE_FAIL,
    ERROR_COM_READ_FAIL,
    ERROR_COM_CLOSE_FAIL,

    ERROR_OPEN_FAIL,
    ERROR_READ_FAIL,
    ERROR_WRITE_FAIL,
    ERROR_FILE_NOT_EXIST,
    ERROR_FILE_CHECK_FAILED,

    ERROR_DB_WRITE_FAIL,
    ERROR_DB_READ_FAIL,
    ERROR_DB_READ_NONE,
    ERROR_DB_DELETE_FAIL,

    ERROR_AUTH_FAILED,
    ERROR_AUTH_UNAUTHORIZED,
    ERROR_CHANGE_PASSWORD_FAILED,

    ERROR_CONNECT_TIMEOUT,
    ERROR_CONNECT_FAIL,

    ERROR_NTP_UPDATE_FAIL,

    ERROR_NOT_EXIST,

    ERROR_TIME_LIMIT,
    ERROR_TIME_OUT,
    ERROR_BUSY,

    ERROR_UNKNOWN = 99
};

struct ErrorStringTable {
    int code;
    const char* str;
};


class Label {
public:
    constexpr static const char *AGENT = "agent";
    constexpr static const char *AGENTS = "agents";
    constexpr static const char *ACCOUNT = "account";
    constexpr static const char *ATTRIBUTES = "attributes";
    constexpr static const char *BOARDS = "boards";
    constexpr static const char *B_NUM = "b_num";
    constexpr static const char *BRAND = "brand";
    constexpr static const char *BOARD_TYPE = "board_type";
    constexpr static const char *CI_TYPE = "ci_type";
    constexpr static const char *CHARGE_STATUS = "charge_status";
    constexpr static const char *COUNT = "count";
    constexpr static const char *DATA = "data";
    constexpr static const char *DATA_SOURCE = "data_source";
    constexpr static const char *DELETED = "deleted";
    constexpr static const char *DEBUG_STATUS = "debug_status";
    constexpr static const char *DESC = "desc";
    constexpr static const char *DESCRIPTION = "description";
    constexpr static const char *DEVICE_INFO = "device_info";
    constexpr static const char *DEVICE_TYPE = "device_type";
    constexpr static const char *DEVICES = "devices";
    constexpr static const char *DRIVERS = "drivers";
    constexpr static const char *DIALOGS = "dialogs";


    constexpr static const char *FILE_NAME = "file_name";
    constexpr static const char *GROUPS = "groups";
    constexpr static const char *HARDWARE = "hardware";
    constexpr static const char *ID = "id";
    constexpr static const char *IS_COLLECT = "is_collect";
    constexpr static const char *LIST = "list";
    constexpr static const char *BAT_LIST = "bat_list";
    constexpr static const char *GROUP_LIST = "group_list";
    constexpr static const char *LIMIT_INTERVAL = "limit_interval";
    constexpr static const char *MAP_IDS = "map_ids";
    constexpr static const char *MAPPER = "mapper";
    constexpr static const char *MD5 = "md5";
    constexpr static const char *NAME = "name";
    constexpr static const char *NUMBER = "number";
    constexpr static const char *PAGE = "page";
    constexpr static const char *PARENT_ID = "parent_id";
    constexpr static const char *PRECISION = "precision";
    constexpr static const char *PROTOCOL = "protocol";
    constexpr static const char *PROTOCOLS = "protocols";
    constexpr static const char *PRODUCT = "product";
    constexpr static const char *REAL_VALUE = "real_value";
    constexpr static const char *READ_SPOT_CNT = "read_spot_cnt";
    constexpr static const char *RESOURCES = "resources";
    constexpr static const char *RESOURCE_ID = "resource_id";
    constexpr static const char *RESULT= "result";
    constexpr static const char *SESSION ="session";
    constexpr static const char *SIZE = "size";
    constexpr static const char *SN = "sn";
    constexpr static const char *SPOTS = "spots";
    constexpr static const char *SPOT_ID = "spot_id";
    constexpr static const char *SPOT_IDS = "spot_ids";
    constexpr static const char *SPOT_TYPE = "spot_type";
    constexpr static const char *SPOT_COUNT = "spot_count";
    constexpr static const char *TASK_ID = "task_id";
    constexpr static const char *TIME = "time";
    constexpr static const char *TIMESTAMP = "timestamp";
    constexpr static const char *TOTAL = "total";
    constexpr static const char *TRANSFER = "transfer";
    constexpr static const char *INDEX = "index";

    constexpr static const char *BUILTIN = "builtin";
    constexpr static const char *PLUSIN = "plugin";
    constexpr static const char *CONFIG_UI = "config_ui";
    constexpr static const char *TEMPERATURE1 = "t1";
    constexpr static const char *TEMPERATURE2 = "t2";
    constexpr static const char *TEMPERATURE = "temperature";
    constexpr static const char *TITLE = "title";
    constexpr static const char *RELAY_STATUS = "relay_status";
    constexpr static const char *PORT = "port";
    constexpr static const char *START_INDEX = "start_index";
    constexpr static const char *PORT_COMBINE_TYPE = "port_combine_type";
    constexpr static const char *GROUP = "group";
    constexpr static const char *SENSOR_TYPE = "sensor_type";
    constexpr static const char *SENSOR_ADDR = "sensor_address";
    constexpr static const char *ADDR_NUM = "addr_num";
    constexpr static const char *CONTENT = "content";
    constexpr static const char *ALARM_CONTENT = "alarm_content";
    constexpr static const char *ALARM_TIME = "alarm_time";
    constexpr static const char *ALARM_STATUS = "alarm_status";
    constexpr static const char *ALARM_RECOVER_TIME = "alarm_recover_time";
    constexpr static const char *STATUS = "status";
    constexpr static const char *VOLTAGE = "voltage";
    constexpr static const char *V_GROUP = "v_group";
    constexpr static const char *I_GROUP = "i_group";
    constexpr static const char *I_COUNT = "i_count";
    constexpr static const char *CURRENT = "current";
    constexpr static const char *REMAIN_VOLUME = "remain_volume";
    constexpr static const char *REMAIN_DISCHARGE_TIME = "remain_discharge_time";
    constexpr static const char *INTER_RESISTANCE = "r";
    constexpr static const char *RESISTANCE_EQUIL = "r_equilibrium";
    constexpr static const char *RESISTANCE_RATE = "r_rate";
    constexpr static const char *VOLT_EQUIL = "v_equilibrium";
    constexpr static const char *I_INDEX = "i_index";
    constexpr static const char *R_COUNT = "r_count";
    constexpr static const char *V_COUNT = "v_count";
    constexpr static const char *ADDRESSING = "addressing";
    constexpr static const char *ADDRESS_STATUS = "address_status";
    constexpr static const char *SOH = "soh";

    constexpr static const char *MODEL = "model";
    constexpr static const char *STD_VOLT = "std_volt";
    constexpr static const char *STD_FLOAT_VOLT = "std_float_volt";
    constexpr static const char *STD_CAPACITY = "std_capacity";
    constexpr static const char *I_RANGE = "i_range";
    constexpr static const char *I_LOAD = "i_load";
    constexpr static const char *I_PORT_INDEX = "i_port_index";
    constexpr static const char *R_BASE = "r_base";
    constexpr static const char *BAT_INDEX = "bat_index";
    constexpr static const char *V_STD = "v_std";
    constexpr static const char *V_STD_FC = "v_std_fc";
    constexpr static const char *VOL_STD = "vol_std";
    constexpr static const char *PORT_LIST = "port_list";
    constexpr static const char *PASSWORD = "password";
    constexpr static const char *ETHERNET = "ethernet";
    constexpr static const char *SOC_FILE = "soc_file";

    constexpr static const char *R_ADDRESS_START = "r_address_start";
    constexpr static const char *R_ADDRESS_END = "r_address_end";
    constexpr static const char *R_INDEX = "r_index";
    constexpr static const char *TIME_START = "time_start";
    constexpr static const char *TIME_END = "time_end";
    constexpr static const char *PLAN_PERIOD = "plan_period";
    constexpr static const char *PLAN_TIME = "plan_time";
    constexpr static const char *EXECUTE_TIME = "execute_time";
    constexpr static const char *COND_FOR_CHARGE = "condition_for_charge";
    constexpr static const char *PERIOD_ON_CHARGE = "period_on_charge";
    constexpr static const char *RETRY_COUNT = "retry_count";

    constexpr static const char *PERIOD_ON_DISCHARGE = "period_on_discharge";
    constexpr static const char *GROUP_V_MAX = "group_v_max";
    constexpr static const char *GROUP_V_MIN = "group_v_min";
    constexpr static const char *FC_V_MAX = "v_fc_max";
    constexpr static const char *FC_V_MIN = "v_fc_min";
    constexpr static const char *CHARGE_V_MAX = "v_charge_max";
    constexpr static const char *DISCHARGE_V_MIN = "v_discharge_min";
    constexpr static const char *V_EQUILIBRIUM_MAX = "v_equilibrium_max";
    constexpr static const char *T_MAX = "t_max";
    constexpr static const char *T_MIN = "t_min";
    constexpr static const char *I_CHARGE_MAX = "i_charge_max";
    constexpr static const char *I_DISCHARGE_MAX = "i_discharge_max";
    constexpr static const char *R_CHANGE_MAX = "r_change_max";
    constexpr static const char *R_EQUILIBRIUM_MAX = "r_equilibrium_max";
    constexpr static const char *RELAY_ALARM = "relay_alarm";

    constexpr static const char *OLD_PASSW = "old_password";
    constexpr static const char *NEW_PASSW = "new_password";
    constexpr static const char *NET_IP = "ip";
    constexpr static const char *NET_MAC = "mac";
    constexpr static const char *NET_MASK = "mask";
    constexpr static const char *NET_GATEWAY = "gateway";

    constexpr static const char *WLIST_SIP = "start_ip";
    constexpr static const char *WLIST_EIP = "end_ip";
    constexpr static const char *S_XBUS = "xbus";
    constexpr static const char *N_SLAVEADDR = "slave_addr";
    constexpr static const char *N_BAUD_RATE = "baudrate";
    constexpr static const char *N_DATA_FORMAT = "dataFormat";
    constexpr static const char *N_TYPE = "type";
    constexpr static const char *N_SNMP_VER = "snmp_version";
    constexpr static const char *N_SNMP_READ = "snmp_read";
    constexpr static const char *N_SNMP_WRITE = "snmp_write";
    constexpr static const char *FW_VERSION = "fw_version";
    constexpr static const char *SYS_VERSION = "sys_version";
    constexpr static const char *UPDATE_AT = "updated_at";
    constexpr static const char *UP_TIME = "up_time";
    constexpr static const char *UNIT = "unit";
    constexpr static const char *VENDOR_INFO = "vendor_info";
    constexpr static const char *VALUE = "value";
    constexpr static const char *VALUE_TYPE = "value_type";
    constexpr static const char *VERSION = "version";
};
#endif
