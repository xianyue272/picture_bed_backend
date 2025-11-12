#ifndef _CFG_H_
#define _CFG_H_

#define CFG_PATH    "/srv/yuncunchu/conf/cfg.json" //配置文件路径

#define CFG_LOG_MODULE "cgi" //为日志系统（见 make_log.h）定义模块名，指明这是 "cgi" 模块的日志。
#define CFG_LOG_PROC   "cfg" //为日志系统定义进程/子模块名，指明这是 "cfg"（配置）相关的日志。

/* -------------------------------------------*/
/**一个 Doxygen 风格的函数注释，解释 get_cfg_value 函数的功能。

 * @brief  从配置文件中得到相对应的参数
 *
 * @param profile   配置文件路径
 * @param tile      配置文件title名称[title]
 * @param key       key
 * @param value    (out)  得到的value,这是将get_cfg_value函数的返回值填入到value中来了即value就是配置文件所在路径（路径是个字符串）（本来该函数应返回char * 但是为了看成不成功返回int，所以多传一个参数用于接受结果，这样的操作以后会经常遇到。）
 *
 * @returns
 *      0 succ, -1 fail
 */
 
/* -------------------------------------------*/
extern int get_cfg_value(const char *profile, char *tile, char *key, char *value);

//获取数据库用户名、用户密码、数据库标示等信息
extern int get_mysql_info(char *mysql_user, char *mysql_pwd, char *mysql_db);


#endif
