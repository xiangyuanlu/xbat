#!/bin/sh
#=================================================
# Description: xweb的安装脚本
# Version: 0.1.0
# Author:
# Date: 2019/08/27
#=================================================

######## 传入参数检测 #########
case "$1" in
	-i|--intall)
	INSTALL="1"
	;;
	-u|--uninstall)
	UNINSTALL="1"
	;;
	-h|--help)
	HELP="1"
;;
*)
# 未知参数
;;
esac
###############################
version="0.1.0"

MODULE_PATH=/xbrother/app/xweb

install(){
	echo "新建驱动文件上传临时目录..."
	[ -d /xbrother/data/driver_upload ] || mkdir -p /xbrother/data/driver_upload
	echo "新建驱动文件工作目录..."
	[ -d /xbrother/app/xtemplate/drivers ] || mkdir -p /xbrother/app/xtemplate/drivers
	echo "新建配置管理数据库目录..."
	[ -d /xbrother/app/xtemplate/cmdb ] || mkdir -p /xbrother/app/xtemplate/cmdb
	echo "xweb 安装完成"
}

uninstall(){
	echo "开始卸载......."
	echo "停止服务......"
	rm -rf $MODULE_PATH
	#调用其它的脚本
	echo "卸载完成......."
}

helpMess(){
	echo " -i, --install 安装系统"
	echo " -u, --uninstall 卸载系统"
	echo " -h, --help 显示提示信息"
}

main(){
	[[ "$INSTALL" == "1" ]] && install && return
	[[ "$UNINSTALL" == "1" ]] && uninstall && return
	[[ "$HELP" == "1" ]] && helpMess && return
	helpMess
}

main
