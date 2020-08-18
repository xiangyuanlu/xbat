if [ -f /xbrother/app/upgrade.tgz ];then
    echo "1 "
    killall xbat
	#1.备份配置数据库、账号信息
    if [ -f /xbrother/app/xbat/xbatConfig.db ]; then
        echo "mv xbatConfig.db"
        mv /xbrother/app/xbat/xbatConfig.db /xbrother/app/
    fi
	if [ -f /xbrother/app/xbat/config/global/auth.json ]; then
        echo "mv auth.json"
        mv /xbrother/app/xbat/config/global/auth.json /xbrother/app/
    fi
	if [ -d /xbrother/app/xbat/config/groupDisChargeParam ]; then
            echo "mv groupDisChargeParam"
            mv /xbrother/app/xbat/config/groupDisChargeParam /xbrother/app
    fi
	#2.删除xbat工作目录
    if [ -d /xbrother/app/xbat ]; then
        rm -rf /xbrother/app/xbat
    fi
	#3.创建工作目录
    mkdir -p /xbrother/app/xbat
	#解压升级文件到工作目录
    #tar -xzf /xbrother/app/upgrade.tgz -C /xbrother/app/xbat/
    gunzip -c /xbrother/app/upgrade.tgz  | tar xvf - -C /xbrother/app/xbat/
	#删除升级文件
    rm -rf /xbrother/app/upgrade.tgz
	#清理
    if [ -f /xbrother/app/xbat/upgrade.tgz ]; then
        echo "rm xbat/upgrade.tgz"
        rm -rf /xbrother/app/xbat/upgrade.tgz
    fi
	#检查告警数据库路径
    if [ ! -d /xbrother/data/xbat ]; then
        mkdir -p /xbrother/data/xbat
    fi
	#拷贝告警数据库
    if [ -f /xbrother/app/xbat/xbatData.db ]; then
        mv /xbrother/app/xbat/xbatData.db /xbrother/data/xbat/
    fi
	#还原配置数据库、账号信息
    if [ -f /xbrother/app/xbatConfig.db ]; then
        mv  /xbrother/app/xbatConfig.db /xbrother/app/xbat/
    fi
	if [ -f /xbrother/app/auth.json ]; then
        mv  /xbrother/app/auth.json /xbrother/app/xbat/config/global/
    fi
	if [ -d /xbrother/app/groupDisChargeParam ]; then
            rm -rf /xbrother/app/xbat/config/groupDisChargeParam
            mv /xbrother/app/groupDisChargeParam /xbrother/app/xbat/config/
    fi
	#启动xbat应用
fi

if [ -f /xbrother/app/xbat/xbat ]; then
    while true
    do
        pids=`ps -ef | grep xbat | grep -v grep|awk '{print $1}'`
        echo "pids=$pids"
        if [ "$pids" = "" ]; then
            echo "restart xbat"
            /xbrother/app/xbat/xbat -f /xbrother/app/xbat/config/global/config.json &
        else
            echo "xbat has started"
        fi
        sleep 10
    done
fi
