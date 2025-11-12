#ifndef  _MAKE_LOG_H_
#define  _MAKE_LOG_H
#include "pthread.h"

int out_put_file(char *path, char *buf);//一个底层函数，用于将 buf 中的内容写入到 path 指定的文件。
int make_path(char *path, char *module_name, char *proc_name);//一个辅助函数，用于根据模块名和进程名动态创建日志文件的路径。
//这是日志的核心实现函数。它接收模块名、进程名、文件名（filename）、行号（line）、函数名（funcname）以及一个可变参数列表（fmt, ...，类似 printf），然后将这些信息格式化成一条日志消息，并调用 out_put_file 写入文件。
int dumpmsg_to_file(char *module_name, char *proc_name, const char *filename,
                        int line, const char *funcname, char *fmt, ...);
#ifndef _LOG
#define LOG(module_name, proc_name, x...) \
        do{ \
		dumpmsg_to_file(module_name, proc_name, __FILE__, __LINE__, __FUNCTION__, ##x);\
	}while(0)
#else
#define LOG(module_name, proc_name, x...)
#endif

//声明了一个全局的互斥锁。dumpmsg_to_file 函数在写入文件前可能会加锁（pthread_mutex_lock），写入后解锁（pthread_mutex_unlock），以保证多线程环境下的日志文件写入不会错乱。
extern pthread_mutex_t ca_log_lock;

#endif


