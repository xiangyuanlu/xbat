#!/bin/sh

count=0
while true
do
    pids=`ps -ef | grep xbat | grep -v grep|awk '{print $1}'`
    echo "pids=$pids"
    if [ "$pids" = "" ]; then
		if [ $count -lt 10 ]; then
			echo -n $(date +"%y-%m-%d %H:%M:%S") " restart xbat " >> /home/xbrother/data/xbat_memlog.txt
			echo  >> /home/xbrother/data/xbat_memlog.txt
			/xbrother/app/xbat/xbat &
			count=$(expr $count + 1)
			sleep 10
		else
			reboot
		fi
    else
        echo "xbat has started"
		count=0
		sleep 10
    fi
done


