#!/bin/bash

# --- 新增这里 (重要) ---
# ----------------------------------------------------
# 您的项目的绝对路径
# 确保这些路径与您的 redis.conf 文件中的设置 *完全* 一致
# ----------------------------------------------------
PROJECT_BASE_DIR="/srv/yuncunchu"
CONF_FILE="$PROJECT_BASE_DIR/conf/redis.conf"
PID_FILE="/srv/yuncunchu/run/redis.pid"
# ----------------------------------------------------


# --- 修改 ---
# 移除了旧的、相对的 NAME 和 FILE 变量
# NAME=redis
# FILE=redis.pid


# 判断文件是否存在 (原函数名 'is_regfile')
is_file_exist()
{
    if [ ! -f $1 ]; then
        #statements
        echo "$1 file not exist..."
        return 1
    fi
    return 0
}

# 根据参数设置redis状态
if [[ $1 = "" ]];then
    echo "please input argument:"
    echo "  start: start redis server"
    echo "  stop: stop redis server"
    echo "  status: show the redis server status"
    exit 1
fi

# --- 修改 ---
# 移除了 'is_directory $NAME' 调用，因为 PID 目录应该已存在
# 并且 NAME 变量已经被绝对路径 PID_FILE 替代

case $1 in
    start)
        # 判断 redis-server 进程是否已经启动...
        ps aux | grep "redis-server" | grep -v grep > /dev/null
        if [ $? -eq 0 ];then
            echo "Redis server is runing ..."
        else
            # --- 修改 ---
            # 移除了 unlink "$NAME/$FILE"
            # 使用绝对路径启动
            
            echo "Redis starting ..."
            redis-server "$CONF_FILE"
            if [ $? -eq 0 ];then
                echo "Redis server start success!!!"
                # 休眠1s, 等待pid文件被创建出来, 再进行后续判断
                sleep 1
                # 使用绝对路径检查 PID 文件
                if is_file_exist "$PID_FILE";then
                    printf "****** Redis server PID: [ %s ] ******\n" $(cat "$PID_FILE")
                    printf "****** Redis server PORT: [ %s ] ******\n" $(awk '/^port /{print $2}' "$CONF_FILE")
                else
                    echo "错误: Redis 似乎已启动, 但 PID 文件 $PID_FILE 未找到."
                    echo "请检查 $CONF_FILE 中的 'pidfile' 配置是否正确, 以及目录权限."
                fi
            fi
        fi
        ;;
    stop)
        # 判断 redis-server 进程是否已经启动...
        ps aux | grep "redis-server" | grep -v grep > /dev/null
        if [ $? -ne 0 ];then
            echo "Redis server is not runing..."
            exit 1
        fi
        echo "Redis stopping ..."
        
        # --- 修改 ---
        # 判断pid文件是否存在
        if is_file_exist "$PID_FILE"; then
            # 读进程文件
            echo "### 通过 $PID_FILE 文件 方式关闭进程 ###"
            PID=$(cat "$PID_FILE")
        else
            # 查找进程ID
            echo "### 通过 查找进程ID 方式关闭进程 ###"
            PID=$(ps aux | grep "redis-server" | grep -v grep | awk '{print $2}')
        fi

        if [ -z "$PID" ]; then
            echo "错误: 找不到 Redis 的 PID."
            exit 1
        fi

        echo Redis server pid = $PID
        
        # 优化：尝试友好关闭 (SIGTERM), 而不是像原脚本那样直接 kill -9
        kill $PID
        sleep 2 # 等待2秒
        
        # 检查是否仍在运行
        if ps -p $PID > /dev/null; then
            echo "Redis 未能友好关闭, 强制执行 kill -9 ..."
            kill -9 $PID
        fi

        if [ $? -ne 0 ]; then
            echo "Redis server stop fail ..."
        else
            echo "Redis server stop success!!!"
            # 成功关闭后，清理 PID 文件
            if [ -f "$PID_FILE" ]; then
                rm "$PID_FILE"
            fi
        fi
        ;;
    status)
        ps aux | grep "redis-server" | grep -v grep > /dev/null
        if [ $? -eq 0 ];then
            echo "Redis server is running..."
            # 增强：同时检查 PID 文件
            if is_file_exist "$PID_FILE"; then
                printf "PID file $PID_FILE 存在, PID: [ %s ]\n" $(cat "$PID_FILE")
            else
                echo "警告: $PID_FILE 文件不存在."
            fi
        else
            echo "Redis server is not running ..."
        fi
        ;;
    *)
        echo "do nothing ..."
        ;;
esac
