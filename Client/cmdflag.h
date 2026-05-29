#ifndef CMDFLAG_H
#define CMDFLAG_H

enum class CMD_FLAG
{
    SUCCESS = 0,
    //错误码
    UNKNOW_ERROR = 1,
    MISSING_PARAM,//缺少必要参数
    DATABASE_ERROR,
    USER_NOT_EXISTS,
    USER_EXISTS,
    PASSWD_ERROR,
    //请求
    LOGIN = 1001,
    LOGOUT = 1002,
    REGIST = 1003,
    UPDATA = 1004,
    //响应
    ON_LOGIN = 2001,
    ON_LOGOUT,
    ON_REGIST,
    ON_UPDATA
};

enum class MSG_FLAG
{
    INFO,
    ERROR,
    WARNING
};

#endif // CMDFLAG_H
