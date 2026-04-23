/**
 * Q1 Part (b) — TCP Upload: Throughput & Completion Time
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-helper.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/ipv4-flow-classifier.h"

#include <fstream>
#include <vector>
#include <map>
#include <iomanip>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Q1_part_b");

struct FlowStats {
    uint64_t  totalBytes  = 0;
    Time      firstRxTime = Seconds(0);
    Time      lastRxTime  = Seconds(0);
    bool      started     = false;
    Time      startTime   = Seconds(0);
};

static std::vector<FlowStats> gStats;

// FIX: plain free function — use MakeBoundCallback(&RxCallback, i) to bind idx
void RxCallback(uint32_t idx, Ptr<const Packet> pkt, const Address& /*addr*/)
{
    FlowStats& s = gStats[idx];
    if (!s.started) {
        s.firstRxTime = Simulator::Now();
        s.started = true;
    }
    s.lastRxTime  = Simulator::Now();
    s.totalBytes += pkt->GetSize();
}

static NodeContainer wifiStaNodes;
static NodeContainer wifiApNode;
static NodeContainer p2pNodes;
static Ipv4InterfaceContainer p2pIfaces;
static Ipv4InterfaceContainer staIfaces;

void BuildTopology(uint32_t N)
{
    wifiStaNodes.Create(N);
    wifiApNode.Create(1);
    p2pNodes.Add(wifiApNode.Get(0));
    p2pNodes.Create(1);

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("500Mbps"));
    p2p.SetChannelAttribute("Delay",   StringValue("50ms"));
    NetDeviceContainer p2pDevs = p2p.Install(p2pNodes);

    YansWifiChannelHelper channel = YansWifiChannelHelper::Default();
    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",    StringValue("ErpOfdmRate54Mbps"),
                                 "ControlMode", StringValue("ErpOfdmRate6Mbps"));

    WifiMacHelper mac;
    Ssid ssid = Ssid("A2-Q1");
    mac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid),
                "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDev = wifi.Install(phy, mac, wifiStaNodes);
    mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
    NetDeviceContainer apDev  = wifi.Install(phy, mac, wifiApNode);

    MobilityHelper mob;
    mob.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mob.Install(wifiApNode);
    mob.Install(wifiStaNodes);
    mob.Install(p2pNodes.Get(1));

    InternetStackHelper stack;
    stack.Install(wifiApNode);
    stack.Install(wifiStaNodes);
    stack.Install(p2pNodes.Get(1));

    Ipv4AddressHelper addr;
    addr.SetBase("192.168.1.0", "255.255.255.0");
    p2pIfaces = addr.Assign(p2pDevs);

    addr.SetBase("10.1.1.0", "255.255.255.0");
    staIfaces  = addr.Assign(staDev);
    addr.Assign(apDev);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();
}

int main(int argc, char* argv[])
{
    uint32_t N         = 3;
    uint64_t fileBytes = 10 * 1024 * 1024;
    double   startDelay = 1.0;

    CommandLine cmd(__FILE__);
    cmd.AddValue("N", "Number of WiFi clients", N);
    cmd.Parse(argc, argv);

    gStats.resize(N);
    BuildTopology(N);

    Ptr<Node> server = p2pNodes.Get(1);
    Ipv4Address serverAddr = p2pIfaces.GetAddress(1);
    uint16_t basePort = 9000;

    for (uint32_t i = 0; i < N; i++) {
        uint16_t port = basePort + i;

        PacketSinkHelper sinkHelper("ns3::TcpSocketFactory",
            InetSocketAddress(Ipv4Address::GetAny(), port));
        ApplicationContainer sinkApp = sinkHelper.Install(server);
        sinkApp.Start(Seconds(0.0));
        sinkApp.Stop(Seconds(200.0));

        Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApp.Get(0));

        // FIX: MakeBoundCallback pre-binds idx as first arg
        // Resulting callback signature matches (Ptr<const Packet>, const Address&)
        sink->TraceConnectWithoutContext("Rx",
            MakeBoundCallback(&RxCallback, i));

        gStats[i].startTime = Seconds(startDelay + 0.01 * i);

        BulkSendHelper bulk("ns3::TcpSocketFactory",
            InetSocketAddress(serverAddr, port));
        bulk.SetAttribute("MaxBytes", UintegerValue(fileBytes));
        bulk.SetAttribute("SendSize", UintegerValue(1448));
        ApplicationContainer clientApp = bulk.Install(wifiStaNodes.Get(i));
        clientApp.Start(gStats[i].startTime);
        clientApp.Stop(Seconds(200.0));
    }

    Simulator::Stop(Seconds(200.0));
    Simulator::Run();
    Simulator::Destroy();

    std::ofstream tpFile("throughput_b.csv");
    std::ofstream ctFile("completion_b.csv");
    tpFile << "client,throughput_mbps\n";
    ctFile << "client,completion_time_s\n";

    std::cout << "\n===== Q1(b): Upload Results =====\n";
    std::cout << std::left
              << std::setw(10) << "Client"
              << std::setw(22) << "Throughput (Mbps)"
              << std::setw(22) << "Completion Time (s)"
              << std::setw(15) << "Total Bytes" << "\n";
    std::cout << std::string(69, '-') << "\n";

    for (uint32_t i = 0; i < N; i++) {
        FlowStats& s = gStats[i];
        double duration = (s.lastRxTime - s.firstRxTime).GetSeconds();
        double tpMbps   = (duration > 0) ? (s.totalBytes * 8.0 / duration / 1e6) : 0;
        double compTime = (s.lastRxTime - s.startTime).GetSeconds();

        std::cout << std::left
                  << std::setw(10) << ("STA " + std::to_string(i+1))
                  << std::setw(22) << tpMbps
                  << std::setw(22) << compTime
                  << std::setw(15) << s.totalBytes << "\n";

        tpFile << (i+1) << "," << tpMbps  << "\n";
        ctFile << (i+1) << "," << compTime << "\n";
    }
    std::cout << "=================================\n";
    tpFile.close();
    ctFile.close();
    std::cout << "Results written to throughput_b.csv and completion_b.csv\n";

    return 0;
}
