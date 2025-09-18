#include<time.h>
#include<sstream>
#include<unistd.h>
#include<iostream>
#include<string.h>
#include<fcntl.h>
#include<stdio.h>
#include<signal.h>
#include<semaphore.h>
#include<algorithm>
#include<errno.h>
#include<sys/time.h>
#include<sys/syscall.h>
#include<sys/stat.h>
#include<sys/types.h>

#ifdef DECLARE_MYSQL_PLUGIN
#include<mysql/mysql.h>
#endif

#include"log.h"
#include"config.h"
#include"run_time.h"
#include"../coroutine/coroutine.h"
#include"../net/reactor.h"
#include"../net/timer.h"

namespace tinyrpc
{

extern Logger::ptr gRpcLogger;
extern Config::ptr gRpcConfig;

static std::atomic_int64_t g_rpc_log_idx {0};
static std::atomic_int64_t g_app_log_idx {0};

void core_dump_handler(int sig)
{
    ERROR_LOG << "progress recieved invaild signal, Exit";
    printf("progress recieved invaild signal, Exit\n");
    gRpcLogger -> flush();
    pthread_join(gRpcLogger -> get_async_rpclogger() -> thread_, NULL);
    pthread_join(gRpcLogger -> get_async_applogger() -> thread_, NULL);

    signal(sig, SIG_DFL);
    raise(sig);
}

class Coroutine;

static thread_local pid_t thread_id_tl = 0;
static pid_t g_pid = 0;

pid_t get_tid()
{
    if(thread_id_tl == 0){
        thread_id_tl = syscall(SYS_gettid);
    }
    return thread_id_tl;
}

bool open_log()
{
    return gRpcLogger == nullptr;
}

LogEvent::LogEvent(LogLevel level, const char *file_name, int line, const char *func_name, LogType type) :
    level_(level),
    file_name_(file_name),
    line_(line),
    func_name_(func_name),
    type_(type)
{}

LogEvent::~LogEvent(){}

std::string level_to_str(LogLevel level)
{
  switch (level){
    case DEBUG: 
        return "DEBUG";
    case INFO:  
        return "INFO";
    case WARN:  
        return "WARN";
    case ERROR: 
        return "ERROR";
    case NONE:  
        return "NONE";
    default:    
        return "DEBUG";
  }
}

LogLevel str_to_level(const std::string &str)
{
    if(str == "DEBUG")
        return LogLevel::DEBUG;
    if(str == "INFO")
        return LogLevel::INFO;
    if(str == "WARN")
        return LogLevel::WARN;
    if(str == "ERROR")
        return LogLevel::ERROR;
    if(str == "NONE")
        return LogLevel::NONE;
    return LogLevel::DEBUG;
}

std::string logtype_to_str(LogType v)
{
    switch(v){
        case APP_LOG:
            return "app";
        case RPC_LOG:
            return "rpc";
        default:
            return "";
    }
}

std::stringstream& LogEvent::get_ss()
{
    gettimeofday(&timeval_, nullptr);
    struct tm time;
    localtime_r(&(timeval_.tv_sec), &time);
    const char *format = "%Y-%m-%d %H:%M:%S";
    char buf[128];
    strftime(buf, sizeof buf, format, &time);

    ss_ << "[" << buf << "." << timeval_.tv_usec << "]\t";

    ss_ << "[" << level_to_str(level_) << "]\t";

    if(g_pid == 0) g_pid = getpid();
    pid_ = g_pid;
    if(thread_id_tl == 0) thread_id_tl = gettid();
    tid_ = thread_id_tl;
    cor_id_ = Coroutine::get_cur_cor() -> get_cor_id();

    ss_ << "[" << pid_ << "]\t" 
        << "[" << tid_ << "]\t" 
        << "[" << cor_id_ << "]\t"
        << "[" << file_name_ << ":" << line_ << "]\t";
    
    RunTime *runtime = get_cur_runtime();
    if(runtime){
        std::string msgno = runtime -> msg_no_;
        if(!msgno.empty()){
            ss_ << "[" << msgno << "]\t";
        }

        std::string interface_name = runtime -> interface_name_;
        if(!interface_name.empty()){
            ss_ << "[" << interface_name << "]\t";
        }
    }

    return ss_;
}

std::string LogEvent::to_string()
{
    return get_ss().str();
}

void LogEvent::log()
{
    ss_ << "\n";
    if(level_ >= gRpcConfig -> log_level_ && type_ == RPC_LOG){
        gRpcLogger -> push_rpclog(ss_.str());
    }
    else if(level_ >= gRpcConfig -> app_log_level_ && type_ == APP_LOG){
        gRpcLogger -> push_applog(ss_.str());
    }
}

LogTmp::LogTmp(LogEvent::ptr ev) : event_(ev)
{}

std::stringstream& LogTmp::get_ss()
{
    return event_ -> get_ss();
}

LogTmp::~LogTmp()
{
    event_ -> log();
}

Logger::Logger(){}

Logger::~Logger()
{
    flush();
    pthread_join(async_rpclogger_ -> thread_, NULL);
    pthread_join(async_applogger_ -> thread_, NULL);
}

Logger* Logger::get_logger()
{
    return gRpcLogger.get();
}

void Logger::init(const char *file_name, const char *file_path, int max_sz, int sync_interval)
{
    if(is_init_) return ;
    sync_inteval_ = sync_interval;
    for(int i = 0; i < 1e6; i ++){
        app_buf_.push_back("");
        buf_.push_back("");
    }

    async_rpclogger_ = std::make_shared<AsyncLogger>(file_name, file_path, max_sz, RPC_LOG);
    async_applogger_ = std::make_shared<AsyncLogger>(file_name, file_path, max_sz, APP_LOG);

    signal(SIGSEGV, core_dump_handler);
    signal(SIGABRT, core_dump_handler);
    signal(SIGTERM, core_dump_handler);
    signal(SIGKILL, core_dump_handler);
    signal(SIGINT, core_dump_handler);
    signal(SIGSTKFLT, core_dump_handler);
    signal(SIGPIPE, SIG_IGN);

    is_init_ = true;
}

void Logger::start()
{
    TimerEvent::ptr ev = std::make_shared<TimerEvent>(sync_inteval_, true, std::bind(&Logger::loop_func, this));
    Reactor::get_reactor() -> get_timer() -> add_timer_event(ev);
}
    
void Logger::loop_func()
{
    std::vector<std::string> app_tmp;
    Mutex::Lock lock1 (app_buf_mtx_);
    app_tmp.swap(app_buf_);
    lock1.unlock();

    std::vector<std::string> tmp;
    Mutex::Lock lock2(buf_mtx_);
    tmp.swap(buf_);
    lock2.unlock();

    async_rpclogger_ -> push(tmp);
    async_applogger_ -> push(app_tmp);
}

void Logger::push_rpclog(const std::string &msg)
{
    Mutex::Lock lock(buf_mtx_);
    buf_.push_back(std::move(msg));
    lock.unlock();
}

void Logger::push_applog(const std::string &msg)
{
    Mutex::Lock lock(app_buf_mtx_);
    app_buf_.push_back(std::move(msg));
    lock.unlock();
}

void Logger::flush()
{
    loop_func();
    async_rpclogger_ -> stop();
    async_rpclogger_ -> flush();

    async_applogger_ -> stop();
    async_applogger_ -> flush();
}

AsyncLogger::AsyncLogger(const char *file_name, const char *file_path, int max_sz, LogType v) :
    file_name_(file_name),
    file_path_(file_path),
    max_sz_(max_sz),
    log_type_(v)
{
    int t = sem_init(&sem_, 0, 0);
    assert(t == 0);

    t = pthread_create(&thread_, nullptr, &AsyncLogger::excute, this);
    assert(t == 0);
    t = sem_wait(&sem_);
    assert(t == 0);
}

AsyncLogger::~AsyncLogger(){}

void* AsyncLogger::excute(void *arg)
{
    AsyncLogger *ptr = reinterpret_cast<AsyncLogger *>(arg);
    int t = pthread_cond_init(&ptr -> cond_, NULL);
    assert(t == 0);

    t = sem_post(&ptr -> sem_);
    assert(t == 0);

    while(1){
        Mutex::Lock lock(ptr -> mtx_);

        while(ptr -> tasks_.empty() && !ptr -> stop_){
            pthread_cond_wait(&(ptr -> cond_), ptr -> mtx_.get_mtx());
        }
        std::vector<std::string> tmp;
        tmp.swap(ptr -> tasks_.front());
        ptr -> tasks_.pop();
        bool stop = ptr -> stop_;

        lock.unlock();

        timeval now;
        gettimeofday(&now, nullptr);

        struct tm now_tm;
        localtime_r(&(now.tv_sec), &now_tm);

        const char *format = "%Y%m%d";
        char date[32];
        strftime(date, sizeof date, format, &now_tm);
        if(ptr -> date_ != std::string(date)){
            ptr -> no_ = 0;
            ptr -> date_ = std::string(date);
            ptr -> need_reopen_ = true;
        }

        if(!ptr -> file_handle_){
            ptr -> need_reopen_ = true;
        }

        std::stringstream ss;
        ss << ptr -> file_path_ << ptr -> file_name_ << "_" << ptr -> date_ << "_" << logtype_to_str(ptr -> log_type_) << "_" << ptr -> no_ << ".log";
        std::string full_file_name = ss.str();

        if(ptr -> need_reopen_){
            if(ptr -> file_handle_){
                fclose(ptr -> file_handle_);
            }

            ptr -> file_handle_ = fopen(full_file_name.c_str(), "a");
            if(ptr -> file_handle_ == nullptr){
                printf("open failed, err = %s \n", strerror(errno));
            }

            ptr -> need_reopen_ = false;
        }

        if(ftell(ptr -> file_handle_) > ptr -> max_sz_){
            fclose(ptr -> file_handle_);

            ptr -> no_ ++;
            std::stringstream ss2;
            ss2 << ptr -> file_path_ << ptr -> file_name_ << "_" << ptr -> date_ << "_" << logtype_to_str(ptr -> log_type_) << "_" << ptr -> no_ << ".log";
            full_file_name = ss2.str();

            ptr -> file_handle_ = fopen(full_file_name.c_str(), "a");
            ptr -> need_reopen_ = false;
        }

        if(!ptr -> file_handle_){
            printf("open log file %s error", full_file_name.c_str());
        }

        for(auto i : tmp){
            if(!i.empty()){
                fwrite(i.c_str(), 1, i.length(), ptr -> file_handle_);
            }
        }
        tmp.clear();
        fflush(ptr -> file_handle_);
        if(stop) break;
    }

    if(!ptr -> file_handle_){
        fclose(ptr -> file_handle_);
    }

    return nullptr;
}

void AsyncLogger::push(std::vector<std::string> &buf)
{
    if(!buf.empty()){
        Mutex::Lock lock(mtx_);
        tasks_.push(buf);
        lock.unlock();
        pthread_cond_signal(&cond_);
    }
}

void AsyncLogger::flush()
{
    if(file_handle_) fflush(file_handle_);
}

void AsyncLogger::stop()
{
    if(!stop_){
        stop_ = true;
        pthread_cond_signal(&cond_);
    }
}

void Exit(int code)
{
    #ifdef DECLARE_MYSQL_PLUGIN
    mysql_library_end();
    #endif

    printf("Start tinyrpc server error! look up log file to get more details.\n");
    gRpcLogger -> flush();
    pthread_join(gRpcLogger -> get_async_rpclogger() -> thread_, NULL);

    _exit(code);
}

}
