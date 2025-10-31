#include <omnetpp.h>
#include "../FileTransferMsg_m.h"
#include "encryption.h"

using namespace omnetpp;
using namespace std;

enum NetworkClientState {
    RESOLVING_DNS,
    WAITING_DNS_RESPONSE,
    READY_FOR_TRANSFER,
    DOWNLOADING,
    UPLOADING,
    IDLE
};

class NetworkClient : public cSimpleModule {
private:
    // Network info
    string myIP;
    string serverHostname;
    string serverIP;
    string routerIP;
    string dnsIP;

    // Client state
    NetworkClientState state;
    string filename;
    int fileSize;
    string mode;

    // DNS
    int nextQueryId;
    bool dnsResolved;

    // Download state
    int expectedChunks;
    int receivedChunks;
    string reconstructedFile;

    // Upload state
    string uploadData;
    int uploadChunks;
    int sentChunks;
    bool uploadStarted;

    // Encryption
    int sessionKey;
    bool encryptionActive;
    int chunkSize;

protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;

    // DNS operations
    void sendDNSQuery();
    void handleDNSResponse(FileTransferMsg *msg);

    // Download operations
    void sendReadRequest();
    void handleDownloadData(FileTransferMsg *msg);

    // Upload operations
    void sendWriteRequest();
    void sendNextUploadChunk();
    string generateUploadData(int size);

    // Common operations
    void handleKeyExchange(FileTransferMsg *msg);
};

Define_Module(NetworkClient);

void NetworkClient::initialize() {
    myIP = par("ipAddress").stdstringValue();
    serverHostname = par("serverHostname").stdstringValue();
    routerIP = par("routerIP").stdstringValue();
    dnsIP = par("dnsIP").stdstringValue();
    filename = par("filename").stdstringValue();
    fileSize = par("fileSize");
    mode = par("mode").stdstringValue();
    chunkSize = par("chunkSize");

    state = RESOLVING_DNS;
    nextQueryId = 1;
    dnsResolved = false;
    expectedChunks = 0;
    receivedChunks = 0;
    sentChunks = 0;
    sessionKey = 0;
    encryptionActive = false;
    uploadStarted = false;

    EV << " Network Client initialized at " << myIP << endl;
    EV << " Target: " << serverHostname << " (mode: " << mode << ")" << endl;
    EV << "Router: " << routerIP << " | DNS: " << dnsIP << endl;

    // Start with DNS resolution
    double delay = par("requestDelay");
    scheduleAt(simTime() + delay, new cMessage("startDNS"));
}

void NetworkClient::handleMessage(cMessage *msg) {
    if (msg->isSelfMessage()) {
        if (strcmp(msg->getName(), "startDNS") == 0) {
            sendDNSQuery();
        } else if (strcmp(msg->getName(), "startTransfer") == 0) {
            if (mode == "upload") {
                sendWriteRequest();
            } else {
                sendReadRequest();
            }
        } else if (strcmp(msg->getName(), "sendNext") == 0) {
            sendNextUploadChunk();
        }
        delete msg;
    } else {
        FileTransferMsg *ftMsg = check_and_cast<FileTransferMsg *>(msg);

        if (ftMsg->getMsgType() == 8) { // DNS_RESPONSE
            handleDNSResponse(ftMsg);
        } else if (ftMsg->getMsgType() == 5) { // KEY_EXCHANGE
            handleKeyExchange(ftMsg);
        } else if (ftMsg->getMsgType() == 2) { // DATA
            handleDownloadData(ftMsg);
        } else if (ftMsg->getMsgType() == 3) { // ACK
            if (ftMsg->getSeqNum() == -2 && state == UPLOADING) {
                EV << " Server ready for upload" << endl;
                uploadStarted = true;
                sendNextUploadChunk();
            } else if (state == UPLOADING && uploadStarted) {
                EV << " Chunk " << ftMsg->getSeqNum() << " acknowledged" << endl;
                if (sentChunks < uploadChunks) {
                    scheduleAt(simTime() + 0.1, new cMessage("sendNext"));
                } else {
                    EV << "Upload complete!" << endl;
                    state = IDLE;
                }
            }
        } else if (ftMsg->getMsgType() == 4) { // ERROR
            EV << " Error: " << ftMsg->getData() << endl;
        }

        delete ftMsg;
    }
}

void NetworkClient::sendDNSQuery() {
    FileTransferMsg *query = new FileTransferMsg("DNS_Query");
    query->setMsgType(7); // DNS_QUERY
    query->setHostname(serverHostname.c_str());
    query->setQueryId(nextQueryId++);
    query->setSourceIP(myIP.c_str());
    query->setDestIP(dnsIP.c_str());

    EV << " Resolving hostname: " << serverHostname << endl;
    state = WAITING_DNS_RESPONSE;
    send(query, "out");
}

void NetworkClient::handleDNSResponse(FileTransferMsg *msg) {
    if (msg->getQueryId() != nextQueryId - 1) return;

    serverIP = msg->getIpAddress();

    if (serverIP.empty()) {
        EV << " DNS resolution failed for " << serverHostname << endl;
        state = IDLE;
        return;
    }

    EV << " DNS resolved: " << serverHostname << " → " << serverIP << endl;
    dnsResolved = true;
    state = READY_FOR_TRANSFER;

    // Start file transfer
    scheduleAt(simTime() + 0.1, new cMessage("startTransfer"));
}

void NetworkClient::sendReadRequest() {
    FileTransferMsg *request = new FileTransferMsg("ReadRequest");
    request->setMsgType(1); // READ_REQUEST
    request->setFilename(filename.c_str());
    request->setSourceIP(myIP.c_str());
    request->setDestIP(serverIP.c_str());

    EV << " Requesting download: " << filename << " from " << serverIP << endl;
    state = DOWNLOADING;
    send(request, "out");
}

void NetworkClient::sendWriteRequest() {
    uploadData = generateUploadData(fileSize);
    uploadChunks = (uploadData.length() + chunkSize - 1) / chunkSize;
    sentChunks = 0;

    FileTransferMsg *request = new FileTransferMsg("WriteRequest");
    request->setMsgType(6); // WRITE_REQUEST
    request->setFilename(filename.c_str());
    request->setFileSize(fileSize);
    request->setSourceIP(myIP.c_str());
    request->setDestIP(serverIP.c_str());

    EV << " Requesting upload: " << filename << " to " << serverIP
       << " (" << fileSize << " bytes)" << endl;
    state = UPLOADING;
    send(request, "out");
}

void NetworkClient::handleKeyExchange(FileTransferMsg *msg) {
    sessionKey = msg->getEncryptionKey();
    encryptionActive = true;

    if (state == DOWNLOADING) {
        expectedChunks = msg->getTotalChunks();
    }

    EV << " Received encryption key: " << sessionKey << endl;

    FileTransferMsg *ack = new FileTransferMsg("KeyACK");
    ack->setMsgType(3);
    ack->setSeqNum(-1);
    ack->setSourceIP(myIP.c_str());
    ack->setDestIP(serverIP.c_str());
    send(ack, "out");
}

void NetworkClient::handleDownloadData(FileTransferMsg *msg) {
    string receivedData = msg->getData();
    string finalData = receivedData;

    if (msg->getEncrypted() && encryptionActive) {
        finalData = EncryptionUtil::decrypt(receivedData, sessionKey);
        EV << " Decrypted chunk " << msg->getSeqNum() << endl;
    }

    reconstructedFile += finalData;
    receivedChunks++;

    EV << " Received chunk " << msg->getSeqNum() << "/" << expectedChunks << endl;

    FileTransferMsg *ack = new FileTransferMsg("ChunkACK");
    ack->setMsgType(3);
    ack->setSeqNum(msg->getSeqNum());
    ack->setSourceIP(myIP.c_str());
    ack->setDestIP(serverIP.c_str());
    send(ack, "out");

    if (msg->isLastChunk()) {
        EV << " Download complete! Received " << reconstructedFile.length()
           << " bytes from " << serverHostname << " (" << serverIP << ")" << endl;
        state = IDLE;
    }
}

void NetworkClient::sendNextUploadChunk() {
    if (!uploadStarted || sentChunks >= uploadChunks) return;

    int startPos = sentChunks * chunkSize;
    int remainingBytes = uploadData.length() - startPos;
    int currentChunkSize = min(chunkSize, remainingBytes);

    string chunkData = uploadData.substr(startPos, currentChunkSize);
    string finalData = chunkData;

    if (encryptionActive) {
        finalData = EncryptionUtil::encrypt(chunkData, sessionKey);
        EV << " Encrypting chunk " << sentChunks << endl;
    }

    FileTransferMsg *dataMsg = new FileTransferMsg("UploadData");
    dataMsg->setMsgType(2);
    dataMsg->setSeqNum(sentChunks);
    dataMsg->setTotalChunks(uploadChunks);
    dataMsg->setFilename(filename.c_str());
    dataMsg->setChunkSize(finalData.length());
    dataMsg->setData(finalData.c_str());
    dataMsg->setEncrypted(encryptionActive);
    dataMsg->setIsLastChunk(sentChunks == uploadChunks - 1);
    dataMsg->setSourceIP(myIP.c_str());
    dataMsg->setDestIP(serverIP.c_str());

    EV << "Uploading chunk " << sentChunks << "/" << uploadChunks << endl;

    send(dataMsg, "out");
    sentChunks++;
}

string NetworkClient::generateUploadData(int size) {
    string content = " UPLOAD from " + myIP + " | Client data. ";
    string result;

    while (result.length() < size) {
        result += content;
    }

    return result.substr(0, size);
}
