#pragma once

#include "main_client.h"

#include <boost/asio.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <memory>

namespace gateway {

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

// HTTP 会话：读一个请求 → 转发 main → 写响应 → 关闭（登录/注册短连接）
class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    HttpSession(tcp::socket socket, MainClient& main);

    void run();

private:
    void read_request();
    void handle_request();
    void close();

    static http::response<http::string_body> dispatch(const http::request<http::string_body>& req,
                                                      MainClient& main);

    tcp::socket socket_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> req_;
    MainClient& main_;
};

// HTTP 监听器：登录/注册入口（复用 gate 的 io_context，不自行 run）
class HttpServer {
public:
    HttpServer(net::io_context& io, const tcp::endpoint& ep, MainClient& main);

private:
    void do_accept();

    net::io_context& io_;
    tcp::acceptor acceptor_;
    MainClient& main_;
};

}  // namespace gateway
