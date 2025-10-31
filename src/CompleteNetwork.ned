// Complete Network NED file with proper package
package multi_client;

import ned.DatarateChannel;

channel EthernetChannel extends DatarateChannel
{
    datarate = 100Mbps;
    delay = 0.5ms;
}

simple NetworkClient
{
    parameters:
        string ipAddress = default("192.168.1.10");
        string serverHostname = default("fileserver.com");
        string routerIP = default("192.168.1.1");
        string dnsIP = default("192.168.1.20");
        string filename = default("test.txt");
        int fileSize @unit(B) = default(1024B);
        double requestDelay @unit(s) = default(1s);
        string mode = default("download");
        int chunkSize @unit(B) = default(512B);
        @display("i=device/laptop");
    gates:
        output out;
        input in;
}

simple Router
{
    parameters:
        string ipAddress = default("192.168.1.1");
        @display("i=device/router");
    gates:
        input in[];
        output out[];
}

simple DNSServer
{
    parameters:
        string ipAddress = default("192.168.1.20");
        double lookupDelay @unit(s) = default(0.01s);
        @display("i=device/server");
    gates:
        input in;
        output out;
}

simple NetworkServer
{
    parameters:
        string ipAddress = default("192.168.1.100");
        int chunkSize @unit(B) = default(512B);
        double processingDelay @unit(s) = default(0.1s);
        bool enableEncryption = default(true);
        @display("i=device/server");
    gates:
        input in;
        output out;
}

network CompleteNetwork
{
    parameters:
        int numClients = default(3);

    submodules:
        client[numClients]: NetworkClient;
        router: Router;
        dnsServer: DNSServer;
        tftpServer: NetworkServer;
    connections:
        // Clients to Router
        for i=0..numClients-1 {
            client[i].out --> EthernetChannel --> router.in++;
            router.out++ --> EthernetChannel --> client[i].in;
        }

        // Router to DNS
        router.out++ --> EthernetChannel --> dnsServer.in;
        dnsServer.out --> EthernetChannel --> router.in++;

        // Router to TFTP Server
        router.out++ --> EthernetChannel --> tftpServer.in;
        tftpServer.out --> EthernetChannel --> router.in++;
}
