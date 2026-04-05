#ifndef BEASTNODE_TEST_PORT_SUPPORT_H_
#define BEASTNODE_TEST_PORT_SUPPORT_H_

#include <boost/asio.hpp>

namespace beastnode::test
{
    inline unsigned short acquireEphemeralPort() {
        namespace net = boost::asio;
        using tcp = net::ip::tcp;

        net::io_context ioContext;
        tcp::acceptor acceptor(ioContext);
        acceptor.open(tcp::v4());
        acceptor.bind(tcp::endpoint(net::ip::make_address("127.0.0.1"), 0));
        return acceptor.local_endpoint().port();
    }
}

#endif // BEASTNODE_TEST_PORT_SUPPORT_H_
