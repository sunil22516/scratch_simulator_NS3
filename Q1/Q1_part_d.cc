/**
 * Q1 Part (d) — Path Loss, Nakagami Fading, AARF, Varying Distances
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/propagation-module.h"
#include "ns3/ipv4-global-routing-helper.h"

#include <fstream>
#include <vector>
#include <iomanip>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Q1_part_d");

struct FlowStats {
    uint64_t totalBytes  = 0;
    Time     firstRxTime = Seconds(0);
    Time     lastRxTime  = Seconds(0);
    bool     started     = false;
    Time     startTime   = Seconds(0);
};

static std::vector<FlowStats> gStats;

// FIX: plain free function — use MakeBoundCallback(&RxCallback, i) to bind idx
void RxCallback(uint32_t idx, Ptr<const Packet> pkt, const Address& /*addr*/)
{
    FlowStats& s = gStats[idx];
    if (!s.started) { s.firstRxTime = Simulator::Now(); s.started = true; }
    s.lastRxTime  = Simulator::Now();
    s.totalBytes += pkt->GetSize();
}

int main(int argc, char* argv[])
{
    uint32_t N        = 3;
    uint64_t fileBytes = 10 * 1024 * 1024;
    double   startDly  = 1.5;
    uint32_t udpRate   = 500000;

    CommandLine cmd(__FILE__);
    // FIX: AddValue requires (name, description, variable) — 3 arguments
    cmd.AddValue("N",       "Number of WiFi clients",    N);
    cmd.AddValue("udpRate", "UDP background rate (bps)", udpRate);
    cmd.Parse(argc, argv);

    std::vector<double> distances = {5.0, 25.0, 50.0};
    while (distances.size() < N) {
        distances.push_back(distances.back() + 25.0);
    }

    gStats.resize(N);

    NodeContainer wifiStaNodes; wifiStaNodes.Create(N);
    NodeContainer wifiApNode;   wifiApNode.Create(1);
    NodeContainer p2pNodes;
    p2pNodes.Add(wifiApNode.Get(0));
    p2pNodes.Create(1);

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("500Mbps"));
    p2p.SetChannelAttribute("Delay",   StringValue("50ms"));
    NetDeviceContainer p2pDevs = p2p.Install(p2pNodes);

    YansWifiChannelHelper channel;
    channel.AddPropagationLoss("ns3::LogDistancePropagationLossModel",
                               "Exponent", DoubleValue(3.0));
    channel.AddPropagationLoss("ns3::NakagamiPropagationLossModel");
    channel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");

    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());
    phy.Set("TxPowerStart", DoubleValue(20.0));
    phy.Set("TxPowerEnd",   DoubleValue(20.0));

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);
    wifi.SetRemoteStationManager("ns3::AarfWifiManager");

    WifiMacHelper mac;
    Ssid ssid = Ssid("A2-Q1d");
    mac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid),
                "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDev = wifi.Install(phy, mac, wifiStaNodes);
    mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
    NetDeviceContainer apDev = wifi.Install(phy, mac, wifiApNode);

    MobilityHelper mob;
    mob.SetMobilityModel("ns3::ConstantPositionMobilityModel");

    Ptr<ListPositionAllocator> apPos = CreateObject<ListPositionAllocator>();
    apPos->Add(Vector(0, 0, 0));
    mob.SetPositionAllocator(apPos);
    mob.Install(wifiApNode);
    mob.Install(p2pNodes.Get(1));

    Ptr<ListPositionAllocator> staPos = CreateObject<ListPositionAllocator>();
    for (uint32_t i = 0; i < N; i++) {
        staPos->Add(Vector(distances[i], 0, 0));
    }
    mob.SetPositionAllocator(staPos);
    mob.Install(wifiStaNodes);

    InternetStackHelper stack;
    stack.Install(wifiApNode);
    stack.Install(wifiStaNodes);
    stack.Install(p2pNodes.Get(1));

    Ipv4AddressHelper addr;
    addr.SetBase("192.168.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pIfaces = addr.Assign(p2pDevs);

    addr.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer staIfaces = addr.Assign(staDev);
    addr.Assign(apDev);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    Ptr<Node> server    = p2pNodes.Get(1);
    Ipv4Address serverAddr = p2pIfaces.GetAddress(1);

    for (uint32_t i = 0; i < N; i++) {
        uint16_t tcpPort = 9000 + i;
        uint16_t udpPort = 8000 + i;

        PacketSinkHelper sinkH("ns3::TcpSocketFactory",
            InetSocketAddress(Ipv4Address::GetAny(), tcpPort));
        ApplicationContainer sinkApp = sinkH.Install(server);
        sinkApp.Start(Seconds(0.0));
        sinkApp.Stop(Seconds(600.0));

        Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApp.Get(0));

        // FIX: MakeBoundCallback pre-binds idx as first arg
        sink->TraceConnectWithoutContext("Rx",
            MakeBoundCallback(&RxCallback, i));

        gStats[i].startTime = Seconds(startDly);

        BulkSendHelper bulk("ns3::TcpSocketFactory",
            InetSocketAddress(serverAddr, tcpPort));
        bulk.SetAttribute("MaxBytes", UintegerValue(fileBytes));
        bulk.Install(wifiStaNodes.Get(i)).Start(gStats[i].startTime);

        PacketSinkHelper udpSink("ns3::UdpSocketFactory",
            InetSocketAddress(Ipv4Address::GetAny(), udpPort));
        udpSink.Install(wifiStaNodes.Get(i)).Start(Seconds(0.0));

        OnOffHelper onoff("ns3::UdpSocketFactory",
            InetSocketAddress(staIfaces.GetAddress(i), udpPort));
        onoff.SetAttribute("DataRate",   DataRateValue(DataRate(udpRate)));
        onoff.SetAttribute("PacketSize", UintegerValue(1024));
        onoff.SetAttribute("OnTime",  StringValue("ns3::ConstantRandomVariable[Constant=1]"));
        onoff.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));
        onoff.Install(server).Start(Seconds(startDly));
    }

    Simulator::Stop(Seconds(600.0));
    Simulator::Run();
    Simulator::Destroy();

    std::ofstream tp("throughput_d.csv");
    std::ofstream ct("completion_d.csv");
    tp << "client,distance_m,throughput_mbps\n";
    ct << "client,distance_m,completion_time_s\n";

    for (uint32_t i = 0; i < N; i++) {
        double dur    = (gStats[i].lastRxTime - gStats[i].firstRxTime).GetSeconds();
        double tpMbps = (dur > 0) ? (gStats[i].totalBytes * 8.0 / dur / 1e6) : 0;
        double comp   = (gStats[i].lastRxTime - gStats[i].startTime).GetSeconds();

        tp << (i+1) << "," << distances[i] << "," << tpMbps << "\n";
        ct << (i+1) << "," << distances[i] << "," << comp   << "\n";
    }
    tp.close();
    ct.close();

    return 0;
}
