#ifndef NET_HTTP_HTTP_DEFINE_H
#define NET_HTTP_HTTP_DEFINE_H

#include<string>
#include<map>

namespace tinyrpc
{

extern std::string g_CRLF;
extern std::string g_CRLF_DOUBLE;
extern std::string content_type_text;
extern const char *default_html_template;

enum HTTPMethod
{
    GET = 1,
    POST = 2,
};

enum HTTPCode
{
    HTTP_OK = 200,
    HTTP_BADREQUEST = 400,
    HTTP_FORBIDDEN = 403,
    HTTP_NOTFOUND = 404,
    HTTP_INTERNALSERVERERROR = 500,
};

const char *HTTPcode_to_str(const int code);

class HTTPHeaderComm
{
public:
    HTTPHeaderComm() = default;
    virtual ~HTTPHeaderComm() = default;
    int get_header_len();
    std::string get_val(const std::string &key);
    void set_key_val(const std::string &key, const std::string &val);
    std::string to_HTTPstr();

    std::map<std::string, std::string> maps_;
};

class HTTPRequestHeader : public HTTPHeaderComm
{

};

class HTTPResponseHeader : public HTTPHeaderComm
{

};

}

#endif