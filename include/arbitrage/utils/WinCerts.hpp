#pragma once

// Include order matters to avoid name‐clashes on Windows
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <openssl/ssl.h>
#include <windows.h>
#include <wincrypt.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>
#include <stdexcept>

// Load all Windows root CAs into the OpenSSL store
inline void load_windows_root_certs(boost::asio::ssl::context& ctx) {
    HCERTSTORE store = CertOpenSystemStoreA(0, "ROOT");

    if (!store) throw std::runtime_error("CertOpenSystemStoreA failed");

    // Get the OpenSSL X509_STORE
    X509_STORE* x509Store = SSL_CTX_get_cert_store(ctx.native_handle());
    if (!x509Store) {
        CertCloseStore(store, 0);
        throw std::runtime_error("SSL_CTX_get_cert_store failed");
    }

    // Enumerate and import each certificate
    PCCERT_CONTEXT certCtx = nullptr;
    while ((certCtx = CertEnumCertificatesInStore(store, certCtx)) != nullptr) {
        const unsigned char* encoded = certCtx->pbCertEncoded;
        X509* x509 = d2i_X509(nullptr, &encoded, certCtx->cbCertEncoded);
        if (x509) {
            X509_STORE_add_cert(x509Store, x509);
            X509_free(x509);
        }
    }

    CertCloseStore(store, 0);
}
