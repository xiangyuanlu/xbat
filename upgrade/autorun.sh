#!/bin/sh

SRCDIR="/media/BOOT"
WKDIR="/xbrother/app/xbat"
TMPDIR="/xbrother/app/"
echo "0" > /sys/class/gpio/gpio173/value
if [ -f $SRCDIR/upgrade.tgz ];then
    echo "1 "
    killall xbat

	if [ -f $SRCDIR/xbm.sh ]; then
        echo "cp xbm.sh"
        cp $SRCDIR/xbm.sh /usr/bin
		chmod +x /usr/bin/xbm.sh
    fi

	if [ -f $SRCDIR/S45app ]; then
        echo "cp S45app"
        cp $SRCDIR/S45app /etc/init.d/S45app
		chmod +x /etc/init.d/S45app
    fi

    if [ -f $SRCDIR/upgrade.tgz ]; then
        echo "cp upgrade.tgz"
        cp $SRCDIR/upgrade.tgz $TMPDIR/upgrade.tgz
    fi

	#1.备份配置数据库、账号信息
    if [ -f $WKDIR/xbatConfig.db ]; then
        echo "mv xbatConfig.db"
        mv $WKDIR/xbatConfig.db $TMPDIR
    fi
	if [ -f $WKDIR/config/global/auth.json ]; then
        echo "mv auth.json"
        mv $WKDIR/config/global/auth.json $TMPDIR
    fi
    if [ -d $WKDIR/config/groupDisChargeParam ]; then
            echo "mv groupDisChargeParam"
            mv $WKDIR/config/groupDisChargeParam $TMPDIR
    fi
	#2.删除xbat工作目录
    if [ -d $WKDIR ]; then
        rm -rf $WKDIR
    fi
	#3.创建工作目录
    mkdir -p $WKDIR
	#解压升级文件到工作目录
    #tar -xzf /xbrother/app/upgrade.tgz -C /xbrother/app/xbat/
    gunzip -c $TMPDIR/upgrade.tgz  | tar xvf - -C $WKDIR
	#删除升级文件
    rm -rf $TMPDIR/upgrade.tgz
	#检查告警数据库路径
    if [ ! -d /xbrother/data/xbat ]; then
        mkdir -p /xbrother/data/xbat
    fi
	#拷贝告警数据库
    if [ -f $WKDIR/xbatData.db ]; then
        mv $WKDIR/xbatData.db /xbrother/data/xbat/
    fi
	#还原配置数据库、账号信息
    if [ -f $TMPDIR/xbatConfig.db ]; then
        mv  $TMPDIR/xbatConfig.db $WKDIR
    fi
	if [ -f $TMPDIR/auth.json ]; then
        mv  $TMPDIR/auth.json $WKDIR/config/global/
    fi
    if [ -d $TMPDIR/groupDisChargeParam ]; then
            rm -rf /xbrother/app/xbat/config/groupDisChargeParam
            mv -f /xbrother/app/groupDisChargeParam /xbrother/app/xbat/config/
    fi
	#启动xbat应用
fi
/usr/bin/xbm.sh &

echo '1' > /sys/class/gpio/gpio173/value
