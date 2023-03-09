#!/bin/sh
[ -f /etc/environment ] && source /etc/environment
ulimit -c ${ULIMIT_CONFIGURATION:-0}

case $1 in
	start|boot)
		tr181-usermanagement -D
		amx_wait_for Users.
		;;
	stop)
		if [ -f /var/run/tr181-usermanagement.pid ]; then
			kill $(cat /var/run/tr181-usermanagement.pid)
		fi
		;;
	debuginfo)
		ubus-cli "Users.?"
		;;
	restart)
		$0 stop
		$0 start
		;;
	log)
		;;
	*)
		echo "Usage: $0 [start|boot|stop|restart|debuginfo|log]"
		;;
esac
