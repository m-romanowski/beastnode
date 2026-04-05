#include "beastnode.h"

int main() {
    beastnode::BeastNodeServer server("127.0.0.1", 9000);
    return server.ssl() ? 0 : 0;
}
