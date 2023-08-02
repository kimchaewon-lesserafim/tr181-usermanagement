#!/bin/sh
[ -f /etc/environment ] && source /etc/environment
ulimit -c ${ULIMIT_CONFIGURATION:-0}
name="tr181-usermanagement"
[ -z ${DEFAULT_ADMIN_PASSWORD} ] && export DEFAULT_ADMIN_PASSWORD="admin"

case $1 in
    start|boot)
        tr181-usermanagement -D
        amx_wait_for Users.
        ;;
    stop|shutdown)
        if [ -f /var/run/${name}.pid ]; then
            kill `cat /var/run/${name}.pid`
        else
            killall ${name}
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
