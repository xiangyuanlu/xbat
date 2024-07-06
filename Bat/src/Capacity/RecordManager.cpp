#include "Capacity/RecordManager.h"

namespace Xbat {
namespace Capacity {

RecordManager &RecordManager::GetInstance() {
    static RecordManager mng;
    return mng;
}

}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
}