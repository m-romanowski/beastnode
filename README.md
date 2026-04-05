# beastnode

`beastnode` is a C++ networking library built around Boost.Beast and Boost.Asio. The current
repository exposes a server runtime for handling HTTP requests, upgrading selected routes to
WebSocket sessions, and wiring custom connection/message callbacks through an event handler. It
also ships a small synchronous native HTTP and WebSocket client surface for localhost and simple
native integrations.

The main public umbrella header is [`src/beastnode.h`](src/beastnode.h). It includes:

- `beastnode::BeastNodeServer`
- `beastnode::BeastNodeHttpClient`
- `beastnode::BeastNodeWebSocketClient`

Current implemented surface:

- `BeastNodeServer`: HTTP/WebSocket server runtime
- `BeastNodeHttpClient`: synchronous HTTP client with common request wrappers and optional TLS support
- `BeastNodeWebSocketClient`: synchronous WebSocket client with text, binary, and optional TLS support

## Project structure

- `src/`: core library code
- `src/main/server/`: Boost.Beast-based HTTP and WebSocket server runtime
- `src/main/client/`: native HTTP and WebSocket client implementations
- `src/main/common/`: HTTP request and response abstractions
- `src/util/`: helper utilities such as JSON access, enum conversion, timers, URL parsing, and UUID generation
- `src/type/`: shared types and aliases
- `samples/`: usage examples for the current API surface
- `lib/`: vendored third-party single-header libraries

## Samples

The `samples/` directory is the current reference for using the project:

- [`samples/server/main.cpp`](samples/server/main.cpp): starts `BeastNodeServer`, registers
  lifecycle callbacks, handles HTTP requests, and upgrades selected routes to WebSocket sessions
- [`samples/server-ssl/main.cpp`](samples/server-ssl/main.cpp): SSL-enabled sample server that
  loads certificate paths from command-line arguments and exposes the same HTTP and WebSocket flow
  over TLS
- [`samples/client-http/main.cpp`](samples/client-http/main.cpp): native HTTP client sample for
  the sample server's `/auth/basic` route
- [`samples/client-websocket/main.cpp`](samples/client-websocket/main.cpp): native WebSocket
  client sample for the sample server's `/node/test_room` route
- [`samples/client-ssl/main.cpp`](samples/client-ssl/main.cpp): native SSL client sample that
  demonstrates both HTTPS and WSS usage against the SSL sample server
- [`samples/client/index.html`](samples/client/index.html): simple browser WebSocket client example
- [`samples/client/authentication.js`](samples/client/authentication.js): browser HTTP request
  example for the sample server's Basic auth route at `/auth/basic`

## Third-party libraries

Primary external foundation:

- [Boost.Beast](https://www.boost.org/libs/beast/): core HTTP and WebSocket implementation used by the server runtime

Additional Boost components used from source includes:

- [Boost.Asio](https://www.boost.org/libs/asio/): asynchronous networking and `io_context` integration
- [Boost.Signals2](https://www.boost.org/doc/libs/release/doc/html/signals2.html): event callback signaling
- [Boost.Multiprecision](https://www.boost.org/libs/multiprecision/): numeric type support in shared type aliases

Vendored headers in `lib/`:

- [`lib/json.hpp`](lib/json.hpp): [nlohmann/json](https://github.com/nlohmann/json)
- [`lib/magic_enum.hpp`](lib/magic_enum.hpp): [magic_enum](https://github.com/Neargye/magic_enum)

## Build

The repository now provides a top-level CMake build. The native build produces the `beastnode`
static library and sample executables.

Default local build with SSL disabled:

```sh
cmake -S . -B build
cmake --build build
```

SSL-enabled build:

```sh
cmake -S . -B build-ssl -DBEASTNODE_ENABLE_SSL=ON
cmake --build build-ssl
```

Install the package to a local prefix:

```sh
cmake --install build --prefix package/beastnode-install
cmake --install build-ssl --prefix package/beastnode-install-ssl
```

Minimal downstream consumer usage:

```cmake
find_package(beastnode CONFIG REQUIRED)
add_executable(app main.cpp)
target_link_libraries(app PRIVATE beastnode::beastnode)
```

Notes:

- C++17 is required
- Boost is acquired through CMake `FetchContent`
- OpenSSL is only required when `BEASTNODE_ENABLE_SSL=ON`
- When an existing local Boost source tree is available at `build/_deps/boost-src`, additional
  build directories reuse it automatically to avoid a second fetch
- Installed packages vendor the required Boost headers so downstream consumers do not need a
  separate Boost package
- When building with `BEASTNODE_ENABLE_SSL=ON`, call
  `BeastNodeServer::loadCertificates(certificateChain, privateKey[, tmpDh])` before `run()`
- Local CMake tooling entry points are available through `lint-cmake` and `format-cmake`
- CI now runs `cmakelint` against the repository CMake files in both build variants

Optional local CMake tooling:

```sh
cmake -S . -B build
cmake --build build --target lint-cmake
cmake --build build --target format-cmake
```

Tooling note:

- `lint-cmake` requires `cmakelint`
- `format-cmake` requires `cmake-format`
- both targets fail with a clear message when the tool is not installed locally

## Running the sample server

Build the default sample server:

```sh
cmake -S . -B build
cmake --build build --target beastnode_sample_server
```

Run it:

```sh
./build/beastnode_sample_server
```

The sample server listens on `127.0.0.1:9000`.

Sample requests:

- plain HTTP request expected to return a sample error response:

```sh
curl -i http://127.0.0.1:9000/
```

- WebSocket route expected by the sample server:

```text
ws://127.0.0.1:9000/node/test_room
```

- Basic auth sample route:

```sh
curl -i http://127.0.0.1:9000/auth/basic
curl -i -u user:password http://127.0.0.1:9000/auth/basic
```

To use the browser sample in [`samples/client/index.html`](samples/client/index.html):

1. Open the file in a browser
2. Set `Server URI` to `ws://127.0.0.1:9000/node/test_room`
3. Click `Connect`
4. Send a text message and expect a `Response ...` echo from the sample server

The browser sample default URI currently points to `ws://localhost:8080`, which does not match the
sample server. Change it before connecting.

To use the HTTP auth sample in [`samples/client/authentication.js`](samples/client/authentication.js):

1. Run the sample server on `127.0.0.1:9000`
2. Execute the script in a page that already has jQuery loaded
3. Use the default credentials `user` / `password`
4. Expect a JSON success response from `GET /auth/basic`

## Native client usage

Minimal HTTP client example:

```cpp
#include "beastnode.h"

beastnode::BeastNodeHttpClient client("127.0.0.1", 9000);
const auto response = client.get("/auth/basic");
const auto created = client.post("/resource", "{\"name\":\"demo\"}", {
    { "Content-Type", "application/json" }
});
```

Minimal WebSocket client example:

```cpp
#include "beastnode.h"

beastnode::BeastNodeWebSocketClient client("127.0.0.1", 9000);
auto connection = client.scopedConnect("/node/test_room");
client.send("hello");
const auto reply = client.receive();
```

Minimal SSL client setup:

```cpp
#include "beastnode.h"

beastnode::BeastNodeHttpClient httpsClient("127.0.0.1", 9443);
httpsClient.enableSsl();
httpsClient.loadCaCertificates("certs/localhost-cert.pem");
const auto response = httpsClient.get("/health");
```

```cpp
#include "beastnode.h"

beastnode::BeastNodeWebSocketClient wssClient("127.0.0.1", 9443);
wssClient.enableSsl();
wssClient.loadCaCertificates("certs/localhost-cert.pem");
wssClient.connect("/node/test_room");
```

Notes:

- The HTTP client exposes `request(method, target, body, headers)` plus convenience wrappers such
  as `get`, `post`, `put`, `patch`, and `del`
- The WebSocket client supports text and binary send/receive flows
- The WebSocket client now supports RAII lifecycle helpers through `scopedConnect(...)`
- Destroying a connected `BeastNodeWebSocketClient` now closes the connection safely
- SSL/TLS client support is available only when the library is built with `BEASTNODE_ENABLE_SSL=ON`
- Using SSL from a non-SSL build throws a clear `logic_error`
- TLS client verification now includes SNI and hostname verification when peer verification is
  enabled
- Method `setVerifyPeer(false)` remains available for controlled local-development and self-signed scenarios

## Native client samples

Build the native client sample targets:

```sh
cmake -S . -B build
cmake --build build --target beastnode_sample_client_http beastnode_sample_client_websocket
```

Run the HTTP client sample against the default sample server:

```sh
./build/beastnode_sample_client_http
```

Run the WebSocket client sample against the default sample server:

```sh
./build/beastnode_sample_client_websocket
```

Build the SSL client sample:

```sh
cmake -S . -B build-ssl -DBEASTNODE_ENABLE_SSL=ON
cmake --build build-ssl --target beastnode_sample_client_ssl beastnode_sample_server_ssl
```

Run the SSL client sample against the SSL sample server:

```sh
./build-ssl/beastnode_sample_client_ssl certs/localhost-cert.pem
```

Notes:

- `beastnode_sample_client_http` defaults to `127.0.0.1:9000` and requests `/auth/basic` with
  the sample credentials
- `beastnode_sample_client_websocket` defaults to `127.0.0.1:9000`, target `/node/test_room`,
  and message `hello`
- `beastnode_sample_client_ssl` defaults to `127.0.0.1:9443`, performs one HTTPS request, then
  performs one WSS round trip
- the SSL sample server now exposes `GET /health` returning `{"secure":true}` as the native HTTPS
  probe route
- the SSL client sample expects the certificate path used to trust the self-signed localhost
  server certificate

## Local tests

Configure and build with tests enabled:

```sh
cmake -S . -B build-tests
cmake --build build-tests \
  --target \
    beastnode_httpresponse_test \
    beastnode_server_e2e_test \
    beastnode_http_client_test \
    beastnode_websocket_client_test
ctest --test-dir build-tests --output-on-failure
```

The smoke tests bind localhost ports and exercise:

- server HTTP and WebSocket flows
- native HTTP client round trip
- native WebSocket client round trip

SSL-enabled client/server test build:

```sh
cmake -S . -B build-tests-ssl -DBEASTNODE_ENABLE_SSL=ON
cmake --build build-tests-ssl \
  --target \
    beastnode_httpresponse_test \
    beastnode_server_e2e_test \
    beastnode_http_client_test \
    beastnode_websocket_client_test \
    beastnode_client_ssl_test \
    beastnode_ssl_sample_server_test
ctest --test-dir build-tests-ssl --output-on-failure
```

## Local SSL on localhost

Build the project with SSL enabled:

```sh
cmake -S . -B build-ssl -DBEASTNODE_ENABLE_SSL=ON
cmake --build build-ssl --target beastnode_sample_server_ssl
```

Generate a self-signed localhost certificate and key:

```sh
mkdir -p certs
openssl req -x509 -nodes -newkey rsa:2048 \
  -keyout certs/localhost-key.pem \
  -out certs/localhost-cert.pem \
  -days 7 \
  -subj "/CN=localhost" \
  -addext "subjectAltName=DNS:localhost,IP:127.0.0.1"
```

Optional DH parameters for `loadCertificates(..., ..., tmpDh)`:

```sh
openssl dhparam -out certs/localhost-dh.pem 2048
```

Run the dedicated SSL sample:

```sh
./build-ssl/beastnode_sample_server_ssl certs/localhost-cert.pem certs/localhost-key.pem certs/localhost-dh.pem
```

Notes for local SSL testing:

- The dedicated SSL sample listens on `127.0.0.1:9443`
- Expected HTTPS probe route for native clients is `https://127.0.0.1:9443/health`
- Expected secure WebSocket route for the browser sample is
  `wss://127.0.0.1:9443/node/test_room`
- If you do not want DH parameters, omit the third argument when starting `beastnode_sample_server_ssl`
- For browser testing with a self-signed certificate, the browser will warn until you explicitly
  trust or bypass the certificate for local development
- You can also test the TLS endpoint with a tool such as:

```sh
curl -k -i https://127.0.0.1:9443/
```
