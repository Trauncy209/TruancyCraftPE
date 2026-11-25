#include "network/RakNetInstance.h"
#include "network/NetEventCallback.h"
#include <cassert>
#include <chrono>
#include <thread>
#include <string>
#include <vector>
#include <iostream>
struct Disconnecting : NetEventCallback {
    RakNetInstance wire;
    bool called=false;
    std::vector<std::string> messages;
    void onConnect(const RakNet::RakNetGUID&) override {
        wire.disconnect();
        for(int i=0;i<100;++i) messages.push_back("Could not connect to TCPE server: packet pool lifetime regression");
        called=true;
    }
};
int main(int argc,char** argv) {
    assert(argc==2);
    RakNetInstance host;
    NetEventCallback server;
    const int port=std::stoi(argv[1]);
    assert(host.host("callback-disconnect",port,4));
    for(int retry=0;retry<8;++retry) {
        Disconnecting client;
        assert(client.wire.connect("127.0.0.1",port));
        auto end=std::chrono::steady_clock::now()+std::chrono::seconds(15);
        while(!client.called&&std::chrono::steady_clock::now()<end) {
            host.runEvents(&server);client.wire.runEvents(&client);
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
        assert(client.called&&client.messages.size()==100);
    }
    host.disconnect();
    std::cout<<"PASS callback can disconnect and reuse packet-pool memory before event dispatch returns\n";
}
