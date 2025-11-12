/**
 * @file login_cgi.c
 * @brief   登陆后台CGI程序
 * @version 1.0
 * @date
 */

#include "fcgi_config.h"
#include "fcgi_stdio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "make_log.h" //日志头文件
#include "util_cgi.h"
#include "deal_mysql.h"
#include "redis_op.h"
#include "cfg.h"
#include "cJSON.h"
#include "des.h"    //加密
#include "base64.h" //base64
#include "md5.h"    //md5
#include <time.h>

#define LOGIN_LOG_MODULE "cgi"
#define LOGIN_LOG_PROC   "login"

// (此处省略 get_login_info, check_user_pwd, set_token, return_login_status 函数，它们保持不变)
// ... (Previous functions: get_login_info, check_user_pwd, set_token, return_login_status) ...

int get_login_info(char *login_buf, char *username, char *pwd)
{
    int ret = 0;

    //解析json包
    //解析一个json字符串为cJSON对象
    cJSON * root = cJSON_Parse(login_buf);
    if(NULL == root)
    {
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "cJSON_Parse err\n");
        ret = -1;
        goto END;
    }

    //返回指定字符串对应的json对象
    //用户
    cJSON *child1 = cJSON_GetObjectItem(root, "user");
    if(NULL == child1)
    {
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "cJSON_GetObjectItem err\n");
        ret = -1;
        goto END;
    }

    LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "child1->valuestring = %s\n", child1->valuestring);
    strcpy(username, child1->valuestring); //拷贝内容

    //密码
    cJSON *child2 = cJSON_GetObjectItem(root, "pwd");
    if(NULL == child2)
    {
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "cJSON_GetObjectItem err\n");
        ret = -1;
        goto END;
    }

    LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "child1->valuestring = %s\n", child1->valuestring);
    strcpy(pwd, child2->valuestring); //拷贝内容

END:
    if(root != NULL)
    {
        cJSON_Delete(root);//删除json对象
        root = NULL;
    }

    return ret;
}

/* -------------------------------------------*/
/**
 * @brief  判断用户登陆情况
 *
 * @param username 		用户名
 * @param pwd 		密码
 *
 * @returns
 * 成功: 0
 * 失败：-1
 */
 /* -------------------------------------------*/
int check_user_pwd( char *username, char *pwd )
{
    char sql_cmd[SQL_MAX_LEN] = {0};
    int ret = 0;

    //获取数据库用户名、用户密码、数据库标示等信息
    char mysql_user[256] = {0};
    char mysql_pwd[256] = {0};
    char mysql_db[256] = {0};
    get_mysql_info(mysql_user, mysql_pwd,  mysql_db);
    LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "mysql_user = %s, mysql_pwd = %s, mysql_db = %s\n", mysql_user, mysql_pwd, mysql_db);

    //connect the database
    MYSQL *conn = msql_conn(mysql_user, mysql_pwd, mysql_db);
    if (conn == NULL)
    {
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "msql_conn err\n");
        return -1;
    }

    //设置数据库编码，主要处理中文编码问题
    mysql_query(conn, "set names utf8");

    //sql语句，查找某个用户对应的密码
    sprintf(sql_cmd, "select password from user_info where user_name='%s'", username);

    //deal result
    char tmp[PWD_LEN] = {0};

    //返回值： 0成功并保存记录集，1没有记录集，2有记录集但是没有保存，-1失败
    process_result_one(conn, sql_cmd, tmp); //执行sql语句，结果集保存在tmp
    if(strcmp(tmp, pwd) == 0)
    {
        ret = 0;
    }
    else
    {
        ret = -1;
    }

    mysql_close(conn);


    return ret;
}

/* -------------------------------------------*/
/**
 * @brief  生成token字符串, 保存!!!redis!!!数据库
 *
 * @param username 		用户名
 * @param token     生成的token字符串
 *
 * @returns
 * 成功: 0
 * 失败：-1
 */
 /* -------------------------------------------*/
int set_token(char *username, char *token)
{
    int ret = 0;
    redisContext * redis_conn = NULL;

    //redis 服务器ip、端口
    char redis_ip[30] = {0};
    char redis_port[10] = {0};

    //读取redis配置信息
    get_cfg_value(CFG_PATH, "redis", "ip", redis_ip);
    get_cfg_value(CFG_PATH, "redis", "port", redis_port);
    LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "redis:[ip=%s,port=%s]\n", redis_ip, redis_port);

    //连接redis数据库
    redis_conn = rop_connectdb_nopwd(redis_ip, redis_port);
    if (redis_conn == NULL)
    {
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "redis connected error\n");
        ret = -1;
        goto END;
    }

    //产生4个1000以内的随机数
    int rand_num[4] = {0};
    int i = 0;

    //设置随机种子
    srand((unsigned int)time(NULL));
    for(i = 0; i < 4; ++i)
    {
        rand_num[i] = rand()%1000;//随机数
    }

    char tmp[1024] = {0};
    sprintf(tmp, "%s%d%d%d%d", username, rand_num[0], rand_num[1], rand_num[2], rand_num[3]);   // token唯一性
    LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "tmp = %s\n", tmp);

    //加密
    char enc_tmp[1024*2] = {0};
    int enc_len = 0;
    ret = DesEnc((unsigned char *)tmp, strlen(tmp), (unsigned char *)enc_tmp, &enc_len);        // 加密
    if(ret != 0)
    {
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "DesEnc error\n");
        ret = -1;
        goto END;
    }

    //to base64
    char base64[1024*3] = {0};
    base64_encode((const unsigned char *)enc_tmp, enc_len, base64);  //base64编码 防止不可见字符
    LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "base64 = %s\n", base64);

    //to md5
    MD5_CTX md5;
    MD5Init(&md5);
    unsigned char decrypt[16];
    MD5Update(&md5, (unsigned char *)base64, strlen(base64) );
    MD5Final(&md5, decrypt);


    char str[100] = { 0 };
    for (i = 0; i < 16; i++)
    {
        sprintf(str, "%02x", decrypt[i]);                       // 最后token转成md5值，定长
        strcat(token, str);
    }

    // redis保存此字符串，用户名：token, 有效时间为24小时
    ret = rop_setex_string(redis_conn, username, 86400, token);
    //ret = rop_setex_string(redis_conn, user, 30, token); //30秒


END:
    if(redis_conn != NULL)
    {
        rop_disconnect(redis_conn);
    }

    return ret;

}

//返回前端情况
void return_login_status(int ret_code, char *token)
{
    char *out = NULL;
    cJSON *root = cJSON_CreateObject();  //创建json项目
    cJSON_AddItemToObject(root, "code", cJSON_CreateNumber(ret_code));//
    cJSON_AddStringToObject(root, "token", token);// {"token":"token"}
    out = cJSON_Print(root);//cJSON to string(char *)

    cJSON_Delete(root);

    if(out != NULL)
    {
        printf(out); //给前端反馈信息
        free(out); //记得释放
    }
}


int main()
{
    //阻塞等待用户连接
    while (FCGI_Accept() >= 0)
    {
        // ====> 添加日志，表示接受到连接 <==== (可选，但有助于调试)
        LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Accepted a new connection.");

        char *contentLength = getenv("CONTENT_LENGTH");
        int len;
        char token[128] = {0};
        char buf[4*1024] = {0};           // 提前定义 buf
        int data_read_success = 0;      // 标志是否成功读取数据

        if( contentLength == NULL ) {
            len = 0;
        } else {
            len = atoi(contentLength); //字符串转整型
        }

        // ======> 先读取数据 <======
        if (len > 0 && len < sizeof(buf) - 1) // 增加长度检查防止溢出
        {
            int read_ret = fread(buf, 1, len, stdin); //从标准输入(web服务器)读取内容
            if(read_ret == len) // 确保读取了期望的字节数
            {
                LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Read %d bytes successfully.\n", len);
                LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "buf = %s\n", buf); // 移动日志到这里
                data_read_success = 1;
            }
            else
            {
                LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "fread() error or incomplete read. Expected %d, got %d\n", len, read_ret);
                // 可以在这里直接返回错误给前端，或者记录日志后跳过处理
            }
        } else if (len >= sizeof(buf) -1) { // 如果长度等于或超过缓冲区大小
             LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Content length %d exceeds or equals buffer size %lu\n", len, sizeof(buf));
             // 请求体过大，记录错误
        } else { // len <= 0
             LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "len = 0 or invalid Content-Length.\n");
        }


        // ======> 后发送 Header <======
        //printf("Content-type: text/html\r\n\r\n"); // HTTP Header 现在在这里发送
        printf("Content-type: application/json\r\n\r\n");


        // ======> 根据是否成功读取数据来决定后续操作 <======
        if (data_read_success)
        {
            //获取登陆用户的信息
            char username[512] = {0};
            char pwd[512] = {0};
            int ret_parse = get_login_info(buf, username, pwd); // 解析 JSON
            if (ret_parse == 0) // JSON 解析成功
            {
                 LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "username = %s, pwd = %s\n", username, pwd);

                 //登陆判断，成功返回0，失败返回-1
                 int ret_check = check_user_pwd( username, pwd );
                 if (ret_check == 0) //登陆成功
                 {
                     //生成token字符串
                     memset(token, 0, sizeof(token));
                     int ret_token = set_token(username, token);
                     if (ret_token == 0) {
                         LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Token generated successfully: %s\n", token);
                         //返回前端登陆情况， 000代表成功
                         return_login_status(HTTP_RESP_OK, token);
                     } else {
                          LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Failed to set token for user %s\n", username);
                          // 返回通用失败，或者定义一个特定的 token 生成失败错误码
                          return_login_status(HTTP_RESP_FAIL, "token generation failed");
                     }

                 }
                 else // 登陆验证失败 (用户名或密码错误)
                 {
                     LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Login failed for user %s (wrong username or password)\n", username);
                     //返回前端登陆情况， 001代表失败
                     return_login_status(HTTP_RESP_FAIL, "login failed");
                 }
            }
            else // JSON 解析失败
            {
                 LOG(LOGIN_LOG_MODULE, LOGIN_LOG_PROC, "Failed to parse login JSON info.\n");
                 // 返回请求格式错误
                 return_login_status(HTTP_RESP_FAIL, "bad request format"); // 或者使用特定的错误码
            }
        }
        else // 如果读取数据失败或 len <= 0
        {
            if (len <= 0) {
                 printf("No data from standard input.<p>\n"); // 如果没有数据，可以回复这个
            } else {
                 // 如果读取失败或请求体过大，返回通用错误
                 return_login_status(HTTP_RESP_FAIL, "failed to read request");
            }
        }
    } // end while (FCGI_Accept)

    return 0;
}
