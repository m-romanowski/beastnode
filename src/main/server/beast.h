#ifndef BEASTNODE_MAIN_SERVER_BEAST_H_
#define BEASTNODE_MAIN_SERVER_BEAST_H_

#ifndef BEASTNODE_ENABLE_SSL
#define BEASTNODE_ENABLE_SSL 0
#endif

#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#if BEASTNODE_ENABLE_SSL
#include <boost/beast/ssl.hpp>
#endif
#include <boost/beast/websocket.hpp>
#include <boost/asio/bind_executor.hpp>
#include <boost/asio/dispatch.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>
#include <boost/make_unique.hpp>
#include <boost/optional.hpp>

namespace beast = boost::beast; // from boost/beast.hpp
namespace net = boost::asio; // from boost/asio.hpp
#if BEASTNODE_ENABLE_SSL
namespace ssl = boost::asio::ssl; // from boost/asio/ssl.hpp
#endif

using tcp = boost::asio::ip::tcp; // from boost/asio/ip/tcp.hpp

#endif // BEASTNODE_MAIN_SERVER_BEAST_H_
