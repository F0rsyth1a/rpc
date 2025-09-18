#include<string>
#include<sstream>

#include"http_define.h"

namespace tinyrpc
{

std::string g_CRLF = "\r\n";
std::string g_CRLF_DOUBLE = "\r\n\r\n";
std::string content_type_text = "text/html;charset = utf-8";
const char *default_html_template = "<html><body><h1>%s</h1><p>%s</p></body></html>";

const char *HTTPcode_to_str(const int code)
{
    switch(code){
        case HTTP_OK:
            return "OK";
        case HTTP_BADREQUEST:
            return "Bad Request";
        case HTTP_FORBIDDEN:
            return "Forbidden";
        case HTTP_NOTFOUND:
            return "Not Found";
        case HTTP_INTERNALSERVERERROR:
            return "Internal Server Error";
        default:
            return "Unknown code";
    }
}

std::string HTTPHeaderComm::get_val(const std::string &key)
{
    return maps_.count(key) ? maps_[key] : "";
}

int HTTPHeaderComm::get_header_len()
{
    int len = 0;
    for(auto [i, j] : maps_){
        len += i.length() + j.length() + 3;
    }
    return len;
}

void HTTPHeaderComm::set_key_val(const std::string &key, const std::string &val)
{
    maps_[key] = val;
}

std::string HTTPHeaderComm::to_HTTPstr()
{
    std::stringstream ss;
    for(auto [i, j] : maps_){
        ss << i << ":" << j << "\r\n";
    }
    return ss.str();
}

}