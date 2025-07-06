#ifndef ARBITRAGE_WEBSOCKET_ROOT_CERTIFICATES_HPP
#define ARBITRAGE_WEBSOCKET_ROOT_CERTIFICATES_HPP

#include <boost/asio/ssl.hpp>
#include <boost/system/error_code.hpp>
namespace ssl = boost::asio::ssl;

/* Load a set of well‐known root certificates into the SSL context.
   This is example code from Boost.Beast. In production, use OS certificate store. */
inline void load_root_certificates(ssl::context& ctx, boost::system::error_code& ec) {
    std::string const cert =
        /* DigiCert High Assurance EV Root CA ... */
        "-----BEGIN CERTIFICATE-----\n"
        "...YOUR_CERT_PEM...\n"
        "-----END CERTIFICATE-----\n";
    ctx.add_certificate_authority(
        boost::asio::buffer(cert.data(), cert.size()), ec);
}
inline void load_root_certificates(ssl::context& ctx) {
    boost::system::error_code ec;
    load_root_certificates(ctx, ec);
    if(ec) throw boost::system::system_error{ec};
}
#endif
