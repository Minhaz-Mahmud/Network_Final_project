packet FileTransferMsg {
    // Message types
    int msgType;           // 1=READ_REQUEST, 2=DATA, 3=ACK, 4=ERROR
                          // 5=KEY_EXCHANGE, 6=WRITE_REQUEST
                          // 7=DNS_QUERY, 8=DNS_RESPONSE
                          // 9=ROUTE_REQUEST
    
    // Transfer info
    int seqNum = 0;
    int totalChunks = 0;
    string filename;
    int fileSize = 0;
    int chunkSize = 0;
    string data;
    bool isLastChunk = false;
    
    // Encryption fields
    bool encrypted = false;
    int encryptionKey = 0;
    string checksum;
    int originalSize = 0;
    
    // Client identification
    int clientId = 0;
    
    // DNS fields
    string hostname;           // Domain name to resolve
    string ipAddress;          // Resolved IP address
    int queryId = 0;           // DNS query identifier
    
    // Routing fields
    string sourceIP;           // Source IP address
    string destIP;             // Destination IP address
    int sourcePort = 0;        // Source port
    int destPort = 0;          // Destination port
    string nextHop;            // Next router/destination
}