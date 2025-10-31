#include <omnetpp.h>
#include "../FileTransferMsg_m.h"
#include <map>

using namespace omnetpp;
using namespace std;

class DNSServer : public cSimpleModule {
private:
    map<string, string> dnsTable;
    string myIP;

protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    void handleDNSQuery(FileTransferMsg *msg);
    void loadDNSRecords();
};

Define_Module(DNSServer);

void DNSServer::initialize() {
    myIP = par("ipAddress").stdstringValue();
    loadDNSRecords();

    EV << "DNS Server initialized at " << myIP << endl;
    EV << "Loaded " << dnsTable.size() << " DNS records" << endl;
}

void DNSServer::loadDNSRecords() {
    dnsTable["fileserver.com"] = "192.168.1.100";
    dnsTable["tftp.example.com"] = "192.168.1.100";
    dnsTable["storage.local"] = "192.168.1.100";
    dnsTable["backup.server.com"] = "192.168.1.101";
    dnsTable["ftp.company.net"] = "192.168.1.102";

    for (auto& entry : dnsTable) {
        EV << "  " << entry.first << " -> " << entry.second << endl;
    }
}

void DNSServer::handleMessage(cMessage *msg) {
    FileTransferMsg *dnsMsg = check_and_cast<FileTransferMsg *>(msg);

    if (dnsMsg->getMsgType() == 7) { // DNS_QUERY
        handleDNSQuery(dnsMsg);
    }

    delete dnsMsg;
}

void DNSServer::handleDNSQuery(FileTransferMsg *msg) {
    string hostname = msg->getHostname();
    string sourceIP = msg->getSourceIP();
    int queryId = msg->getQueryId();

    EV << "DNS Query from " << sourceIP << " for: " << hostname << " (ID: " << queryId << ")" << endl;

    FileTransferMsg *response = new FileTransferMsg("DNS_Response");
    response->setMsgType(8);
    response->setQueryId(queryId);
    response->setHostname(hostname.c_str());
    response->setSourceIP(myIP.c_str());
    response->setDestIP(sourceIP.c_str());

    auto it = dnsTable.find(hostname);
    if (it != dnsTable.end()) {
        response->setIpAddress(it->second.c_str());
        EV << "Resolved: " << hostname << " -> " << it->second << endl;
    } else {
        response->setIpAddress("");
        EV << "Not found: " << hostname << endl;
    }

    EV << "Sending DNS response to " << sourceIP << endl;

    // Send immediately - NO SCHEDULING!
    send(response, "out");
}
