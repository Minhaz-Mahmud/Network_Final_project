// Complete src/Modules/router.cc
#include <omnetpp.h>
#include "../FileTransferMsg_m.h"
#include <map>

using namespace omnetpp;
using namespace std;

class Router : public cSimpleModule {
private:
    string myIP;
    map<string, int> routingTable;

protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    void buildRoutingTable();
    int getOutputGateForIP(const string& destIP);
    void routeMessage(FileTransferMsg *msg);
};

Define_Module(Router);

void Router::initialize() {
    myIP = par("ipAddress").stdstringValue();
    buildRoutingTable();

    EV << "Router initialized at " << myIP << endl;
    EV << "Routing table entries: " << routingTable.size() << endl;
}

void Router::buildRoutingTable() {
    // Build routing table: IP -> output gate index
    routingTable["192.168.1.10"] = 0;   // Client 0
    routingTable["192.168.1.11"] = 1;   // Client 1
    routingTable["192.168.1.12"] = 2;   // Client 2
    routingTable["192.168.1.20"] = 3;   // DNS Server
    routingTable["192.168.1.100"] = 4;  // TFTP Server

    for (auto& entry : routingTable) {
        EV << "  " << entry.first << " -> gate[" << entry.second << "]" << endl;
    }
}

void Router::handleMessage(cMessage *msg) {
    FileTransferMsg *packet = check_and_cast<FileTransferMsg *>(msg);

    string sourceIP = packet->getSourceIP();
    string destIP = packet->getDestIP();
    int msgType = packet->getMsgType();

    // Debug: show what gate the message arrived from
    EV << "Router received from gate " << msg->getArrivalGate()->getIndex()
       << " (type " << msgType << ")" << endl;

    // Determine message type name
    string msgTypeName;
    switch(msgType) {
        case 1: msgTypeName = "READ_REQ"; break;
        case 2: msgTypeName = "DATA"; break;
        case 3: msgTypeName = "ACK"; break;
        case 5: msgTypeName = "KEY_EXCHANGE"; break;
        case 6: msgTypeName = "WRITE_REQ"; break;
        case 7: msgTypeName = "DNS_QUERY"; break;
        case 8: msgTypeName = "DNS_RESPONSE"; break;
        default: msgTypeName = "UNKNOWN"; break;
    }

    EV << "Routing packet: " << msgTypeName << " from " << sourceIP
       << " to " << destIP << endl;

    routeMessage(packet);
}

void Router::routeMessage(FileTransferMsg *msg) {
    string destIP = msg->getDestIP();

    // Find output gate
    int outGate = getOutputGateForIP(destIP);

    if (outGate >= 0 && outGate < gateSize("out")) {
        EV << "  Forwarding to gate[" << outGate << "]" << endl;
        send(msg, "out", outGate);
    } else {
        EV << "  No route to " << destIP << " (calculated gate: " << outGate << ")" << endl;
        delete msg;
    }
}

int Router::getOutputGateForIP(const string& destIP) {
    auto it = routingTable.find(destIP);
    if (it != routingTable.end()) {
        return it->second;
    }

    EV << "  Warning: No routing entry for " << destIP << endl;
    return -1;
}
