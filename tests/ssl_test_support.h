#ifndef BEASTNODE_TESTS_SSL_TEST_SUPPORT_H_
#define BEASTNODE_TESTS_SSL_TEST_SUPPORT_H_

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace beastnode::test
{
    class ScopedTestCertificates
    {
    public:
        ScopedTestCertificates() {
            const auto uniqueSuffix = std::to_string(
                std::chrono::steady_clock::now().time_since_epoch().count()
            );

            mDirectory = std::filesystem::temp_directory_path() / ("beastnode-test-certs-" + uniqueSuffix);
            std::filesystem::create_directories(mDirectory);

            mCertificatePath = (mDirectory / "server-cert.pem").string();
            mPrivateKeyPath = (mDirectory / "server-key.pem").string();

            writeFile(mCertificatePath, certificate());
            writeFile(mPrivateKeyPath, privateKey());
        }

        ~ScopedTestCertificates() {
            std::error_code errorCode;
            std::filesystem::remove_all(mDirectory, errorCode);
        }

        const std::string& certificatePath() const {
            return mCertificatePath;
        }

        const std::string& privateKeyPath() const {
            return mPrivateKeyPath;
        }

    private:
        static void writeFile(const std::string& path, const std::string& contents) {
            std::ofstream stream(path, std::ios::binary);
            stream << contents;
        }

        static const std::string& certificate() {
            static const std::string value =
                // Test-only self-signed localhost certificate fixture.
                "-----BEGIN CERTIFICATE-----\n"
                "MIICwzCCAaugAwIBAgIJAL870T7pJqAvMA0GCSqGSIb3DQEBCwUAMBQxEjAQBgNV\n"
                "BAMMCWxvY2FsaG9zdDAeFw0yNjA0MDUxODA3NDFaFw0yNjA1MDUxODA3NDFaMBQx\n"
                "EjAQBgNVBAMMCWxvY2FsaG9zdDCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoC\n"
                "ggEBANCHVTrEauJB7Vqh8e5Q0WU9zQ6AAvCQIcTRRe9xs716Ol8v43B/isNrZJe4\n"
                "LezhtTFyW2eModLj8szv6IiD+BkXu/4BbroTBh+f8mSI77g0h76GgODflyTJtXHL\n"
                "BpSDg1iaWiT5CMhZWbtULvdV75HeJmfuyx9L4rFgWjQ/JT2Lbk3DLB7ZytvRqFMl\n"
                "SAwTGNF+yF3gKsHCO3VNW2HehEZIjTOgvkn6C8MHJg8uDtRPxRr2WgVGc+lnzsWN\n"
                "vMmZWcXH3VGaH/DZL595+KxSAxemd0GXYYXTP53gDDG58wuvjg9hr+B7FKuW1yQ1\n"
                "Hi1Z2olnmidEYuGjX7fIa7CZai8CAwEAAaMYMBYwFAYDVR0RBA0wC4IJbG9jYWxo\n"
                "b3N0MA0GCSqGSIb3DQEBCwUAA4IBAQBbN+O42mkReJ2VZW83myIINErgHizvAwv8\n"
                "qy8kTwYOwjw6RarLvmFNqwkBD9hNsbAxVTxPr6Q1V6u5jznqlYHTXWjskBLWK+Lr\n"
                "bymcqQD8mhiJv5Rf8WFxKwnvB6aPtjM44L672HyKErxyig8+cgkGDzMRgxHhWP8G\n"
                "UgZbS3DDrb3vTW+44e51LMK1l39+p4Vqf+ofO27Vch9UF5BDv7co7kVNNvBM/mGX\n"
                "yHW3I3+WzAv8k95JA7lIUm5r+dBLrhxk6Dw+tXIKi3RLX3X2QJdV5/2zlhWWqWUl\n"
                "iQhAYmx+yAvQMoJiY6XWw4qEbQSY0BMgWmL+jN2RmqHbgekDPseI\n"
                "-----END CERTIFICATE-----\n";

            return value;
        }

        static const std::string& privateKey() {
            static const std::string value =
                "-----BEGIN PRIVATE KEY-----\n"
                "MIIEvQIBADANBgkqhkiG9w0BAQEFAASCBKcwggSjAgEAAoIBAQDQh1U6xGriQe1a\n"
                "ofHuUNFlPc0OgALwkCHE0UXvcbO9ejpfL+Nwf4rDa2SXuC3s4bUxcltnjKHS4/LM\n"
                "7+iIg/gZF7v+AW66EwYfn/JkiO+4NIe+hoDg35ckybVxywaUg4NYmlok+QjIWVm7\n"
                "VC73Ve+R3iZn7ssfS+KxYFo0PyU9i25Nwywe2crb0ahTJUgMExjRfshd4CrBwjt1\n"
                "TVth3oRGSI0zoL5J+gvDByYPLg7UT8Ua9loFRnPpZ87FjbzJmVnFx91Rmh/w2S+f\n"
                "efisUgMXpndBl2GF0z+d4AwxufMLr44PYa/gexSrltckNR4tWdqJZ5onRGLho1+3\n"
                "yGuwmWovAgMBAAECggEAAu/VAHXht3wMNrmPKbcTq+RZ7flZkT/Gafo0jPHCAUom\n"
                "Zk7LWjtBngz2JrjeVLa9EYw1w1iUst6o/b/nO3z4UoomCKbGg3JfJLTg+g9/qM18\n"
                "l+9XA1PC0i7REmA0oITVpbrOyDSFriSsAdpmqu8X56sESXRwgelUsQDVZGT7RkmY\n"
                "6sR1kKrnd1ej3ALfOTm/U6ZOv5Yoj8VaEkJxmhFxkLmTfb7bVjXtoLaZdXvsgHrb\n"
                "YuuvI2VKhXNpPW3j2Bm3UnZGNwCQ9E2D4z4W3CGmp0FV1Ib7r0zB5/ikLQItoUBp\n"
                "h5W1e7HBKgVBKyXX02jSiS2SQMSYoRyRAGcFwAY70QKBgQDrJEB0dBqc9vT0oBpa\n"
                "7RAkF2Y8txBpk1bz7NfDcNdvuDrERTj8X8vkX1dox9CWqGA/EmCjiXIVDlucNkqi\n"
                "/99/4VKBj+3EG8Eat7rmTYD5we+KArcEtsdmXJ4ou91pCsXE6KP0yGPLXNDQvBUK\n"
                "9cySI70pB3vjHxRdtj7UuUFnqQKBgQDjBryXvF4RQgY/3HF7p8GfvumP11/wWfzv\n"
                "cQS/diVp7xbgsdhXZCTEv/uv8UdI6LdB3ZMzRaBAJALaZ5BoSFKOre5gHhf8LkXK\n"
                "6xS/Gir1qyS8eBBJULn4q+NE6N2/sQXcAyxgkGXRRlYyrBML74lqPAhYn2izbeke\n"
                "BxPywhiKFwKBgBLAH0up/n1JzBq9sZxSjxjxrLtmta5Vi3eECWiSVPuZq0X/Zx3o\n"
                "3a9mUugOFvoMjzA4XPBtg2VecbuxMJ5y3PWrmBKw0Xrz46AnyoWW5JQF/P36XXHI\n"
                "yXnGJO6GnI9FxqN/EaPxXtPWoOgkN2FaXGfC5dChwiVIUy1t3PDFnQuRAoGAGEiG\n"
                "L6zEWxA23unTcaiV+2JOVUZySqE1ft8V5OzcP6KFTe939pENpcXrQ/yI5XGO+Iqc\n"
                "ziUqaPHxJC9jsOPbgMt17e4KHr1MVdIjW/WOlsyBl284Pr9VxRWNr7dA0No8iDYG\n"
                "ryWC3ompeq4RM3uhtS1Kr0AN0PN2tfGH3rWILm0CgYEAxSCvLcfoswF7NaglkwFr\n"
                "p2/HyhJhBtGACrGXSBZD8IhaCSEswAQaSym4qAAcm4mIWyDpfcpOb3r54bUoU6W8\n"
                "LL1cxNxCfgiclZK/c1/cuu8BOsmjnqEtxUTvthX4evAEQ53yXIfzgNzbatB9Bryu\n"
                "KKprhHXwZ+9U2wdUlcqFsPg=\n"
                "-----END PRIVATE KEY-----\n";

            return value;
        }

        std::filesystem::path mDirectory;
        std::string mCertificatePath;
        std::string mPrivateKeyPath;
    };
}

#endif // BEASTNODE_TESTS_SSL_TEST_SUPPORT_H_
