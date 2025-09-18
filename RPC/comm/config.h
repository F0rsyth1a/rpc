#ifndef COMM_CONFIG_H
#define COMM_CONFIG_H

#include<string>
#include<memory>
#include<map>
#include<tinyxml.h>

namespace tinyrpc
{

enum LogLevel {
    DEBUG = 1,
    INFO = 2,
    WARN = 3,
    ERROR = 4,
    NONE = 5,
};

class Config
{
public:
    typedef std::shared_ptr<Config> ptr;

    Config(const char *file_path);
    ~Config();

    void read_conf();
    void read_db_conf(TiXmlElement *node);
    void read_log_conf(TiXmlElement *node);

    TiXmlElement *get_xmlnode(const std::string &name);

    std::string log_path_;
    std::string log_prefix_;
    int log_max_sz_ {0};
    LogLevel log_level_ {LogLevel::DEBUG};
    LogLevel app_log_level_ {LogLevel::DEBUG};
    int log_sync_inteval_ {500};

    int cor_stk_sz_ {0};
    int cor_pool_sz_ {0};

    int msg_req_len_ {0};

    int max_conn_timeout_ {0};
    int iothread_num_ {0};
    
    int timewheel_bucket_num_ {0};
    int timewheel_inteval_ {0};

private:
    std::string file_path_;
    TiXmlDocument *xml_file_;
};

}


#endif