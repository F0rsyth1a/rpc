#ifndef COMM_LOG_H
#define COMM_LOG_H

#include<sstream>
#include<time.h>
#include<sys/time.h>
#include<sys/types.h>
#include<pthread.h>
#include<unistd.h>
#include<memory>
#include<vector>
#include<queue>
#include<semaphore.h>

#include"mutex.h"
#include"config.h"

namespace tinyrpc
{

extern tinyrpc::Config::ptr gRpcConfig;

template <typename... Args>
std::string format_string(const char *str, Args&&... args)
{
    int len = snprintf(nullptr, 0, str, args...);

    std::string res;
    if(len > 0){
        res.resize(len);
        snprintf(&res[0], len + 1, str, args...);
    }

    return res;
}

enum LogType
{
    RPC_LOG = 1,
    APP_LOG = 2,
};

pid_t get_tid_t();
LogLevel str_to_level(const std::string &str);
std::string level_to_str(LogLevel v);
std::string logtype_to_str(LogType v);
bool open_log();

class LogEvent
{
public:
    typedef std::shared_ptr<LogEvent> ptr;
    LogEvent(LogLevel level, const char *file_name, int line, const char *func_name, LogType type);
    ~LogEvent();
    std::stringstream &get_ss();
    std::string to_string();
    void log();

private:
    timeval timeval_;
    LogLevel level_;
    pid_t pid_ {0};
    pid_t tid_ {0};
    int cor_id_ {0};

    const char *file_name_;
    int line_ {0};
    const char *func_name_;

    LogType type_;
    std::string msg_no_;

    std::stringstream ss_;
};

class LogTmp
{
public:
    explicit LogTmp(LogEvent::ptr event);
    ~LogTmp();
    std::stringstream &get_ss();

private:
    LogEvent::ptr event_;
};

class AsyncLogger
{
public:
    typedef std::shared_ptr<AsyncLogger> ptr;
    AsyncLogger(const char *file_name, const char *file_path, int max_sz, LogType log_type);
    ~AsyncLogger();
    void push(std::vector<std::string> &buf);
    void flush();
    static void *excute(void *);
    void stop();

    std::queue<std::vector<std::string>> tasks_;

    pthread_t thread_;
    sem_t sem_;

private:
    const char *file_name_;
    const char *file_path_;
    int max_sz_ {0};
    LogType log_type_;
    int no_ {0};
    bool need_reopen_ {false};
    FILE *file_handle_ {nullptr};
    std::string date_;

    Mutex mtx_;
    pthread_cond_t cond_;
    bool stop_ {false};
};

class Logger
{
public:
    typedef std::shared_ptr<Logger> ptr;
    static Logger *get_logger();
    Logger();
    ~Logger();

    void init(const char *file_name, const char *file_path, int max_sz, int sync_inteval);

    void push_rpclog(const std::string &log_msg);
    void push_applog(const std::string &log_msg);
    void loop_func();

    void flush();
    void start();

    AsyncLogger::ptr get_async_rpclogger()
    {
        return async_rpclogger_;
    }
    AsyncLogger::ptr get_async_applogger()
    {
        return async_applogger_;
    }

    std::vector<std::string> app_buf_;
    std::vector<std::string> buf_;

private:
    Mutex app_buf_mtx_;
    Mutex buf_mtx_;
    bool is_init_ {false};
    AsyncLogger::ptr async_rpclogger_;
    AsyncLogger::ptr async_applogger_;
    int sync_inteval_ {0};
};

void Exit(int code);

#define DEBUG_LOG \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::DEBUG >= tinyrpc::gRpcConfig -> log_level_) \ 
        tinyrpc::LogTmp(tinyrpc::LogEvent::ptr(new tinyrpc::LogEvent(tinyrpc::LogLevel::DEBUG, __FILE__, __LINE__, __func__, tinyrpc::LogType::RPC_LOG))).get_ss()

#define INFO_LOG \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::INFO >= tinyrpc::gRpcConfig -> log_level_) \ 
        tinyrpc::LogTmp(tinyrpc::LogEvent::ptr(new tinyrpc::LogEvent(tinyrpc::LogLevel::INFO, __FILE__, __LINE__, __func__, tinyrpc::LogType::RPC_LOG))).get_ss()

#define WARN_LOG \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::WARN >= tinyrpc::gRpcConfig -> log_level_) \ 
        tinyrpc::LogTmp(tinyrpc::LogEvent::ptr(new tinyrpc::LogEvent(tinyrpc::LogLevel::WARN, __FILE__, __LINE__, __func__, tinyrpc::LogType::RPC_LOG))).get_ss()

#define ERROR_LOG \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::ERROR >= tinyrpc::gRpcConfig -> log_level_) \ 
        tinyrpc::LogTmp(tinyrpc::LogEvent::ptr(new tinyrpc::LogEvent(tinyrpc::LogLevel::ERROR, __FILE__, __LINE__, __func__, tinyrpc::LogType::RPC_LOG))).get_ss()

#define APP_DEBUG_LOG(str, ...) \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::DEBUG >= tinyrpc::gRpcConfig -> app_log_level_){ \
        tinyrpc::Logger::get_logger() -> push_applog( \
            tinyrpc::LogEvent(tinyrpc::LogLevel::DEBUG, __FILE__, __LINE__, __func__, tinyrpc::LogType::APP_LOG).to_string() + "[" + std::string(__FILE__) + ":" + std::to_string(__LINE__) + "]\t" + \
            tinyrpc::format_string(str, ##__VA_ARGS__) + "\n" \
        ); \
    }

#define APP_INFO_LOG(str, ...) \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::INFO >= tinyrpc::gRpcConfig -> app_log_level_){ \
        tinyrpc::Logger::get_logger() -> push_applog( \
            tinyrpc::LogEvent(tinyrpc::LogLevel::INFO, __FILE__, __LINE__, __func__, tinyrpc::LogType::APP_LOG).to_string() + "[" + std::string(__FILE__) + ":" + std::to_string(__LINE__) + "]\t" + \
            tinyrpc::format_string(str, ##__VA_ARGS__) + "\n" \
        ); \
    }

#define APP_WARN_LOG(str, ...) \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::WARN >= tinyrpc::gRpcConfig -> app_log_level_){ \
        tinyrpc::Logger::get_logger() -> push_applog( \
            tinyrpc::LogEvent(tinyrpc::LogLevel::WARN, __FILE__, __LINE__, __func__, tinyrpc::LogType::APP_LOG).to_string() + "[" + std::string(__FILE__) + ":" + std::to_string(__LINE__) + "]\t" + \
            tinyrpc::format_string(str, ##__VA_ARGS__) + "\n" \
        ); \
    }

#define APP_ERROR_LOG(str, ...) \
    if(tinyrpc::open_log() && tinyrpc::LogLevel::ERROR >= tinyrpc::gRpcConfig -> app_log_level_){ \
        tinyrpc::Logger::get_logger() -> push_applog( \
            tinyrpc::LogEvent(tinyrpc::LogLevel::ERROR, __FILE__, __LINE__, __func__, tinyrpc::LogType::APP_LOG).to_string() + "[" + std::string(__FILE__) + ":" + std::to_string(__LINE__) + "]\t" + \
            tinyrpc::format_string(str, ##__VA_ARGS__) + "\n" \
        ); \
    }

} 

#endif