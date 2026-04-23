/**
 * Q1 Part (c) — TCP Upload + UDP Background
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"

#include <fstream>
#include <vector>
#include <iomanip>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Q1_part_c");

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
    uint32_t N          = 3;
    uint64_t fileBytes  = 10 * 1024 * 1024;
    double   startDelay = 1.0;
    uint32_t udpRate    = 500000;

    CommandLine cmd(__FILE__);
    cmd.AddValue("N",       "Number of WiFi clients",    N);
    cmd.AddValue("udpRate", "UDP downstream rate (bps)", udpRate);
    cmd.Parse(argc, argv);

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

    YansWifiChannelHelper channel = YansWifiChannelHelper::Default();
    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",    StringValue("ErpOfdmRate54Mbps"),
                                 "ControlMode", StringValue("ErpOfdmRate6Mbps"));

    WifiMacHelper mac;
    Ssid ssid = Ssid("A2-Q1c");
    mac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid),
                "ActiveProbing", BooleanValue(false));
    NetDeviceContainer staDev = wifi.Install(phy, mac, wifiStaNodes);
    mac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
    NetDeviceContainer apDev = wifi.Install(phy, mac, wifiApNode);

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
    Ipv4InterfaceContainer p2pIfaces = addr.Assign(p2pDevs);
    addr.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer staIfaces = addr.Assign(staDev);
    addr.Assign(apDev);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    Ptr<Node> server    = p2pNodes.Get(1);
    Ipv4Address serverAddr = p2pIfaces.GetAddress(1);
    uint16_t tcpBasePort = 9000;
    uint16_t udpBasePort = 8000;

    for (uint32_t i = 0; i < N; i++) {
        uint16_t tcpPort = tcpBasePort + i;

        PacketSinkHelper sinkH("ns3::TcpSocketFactory",
            InetSocketAddress(Ipv4Address::GetAny(), tcpPort));
        ApplicationContainer sinkApp = sinkH.Install(server);
        sinkApp.Start(Seconds(0.0));
        sinkApp.Stop(Seconds(300.0));

        Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApp.Get(0));

        // FIX: MakeBoundCallback pre-binds idx as first arg
        sink->TraceConnectWithoutContext("Rx",
            MakeBoundCallback(&RxCallback, i));

        gStats[i].startTime = Seconds(startDelay + 0.01 * i);

        BulkSendHelper bulk("ns3::TcpSocketFactory",
            InetSocketAddress(serverAddr, tcpPort));
        bulk.SetAttribute("MaxBytes", UintegerValue(fileBytes));
        bulk.SetAttribute("SendSize", UintegerValue(1448));
        ApplicationContainer clientApp = bulk.Install(wifiStaNodes.Get(i));
        clientApp.Start(gStats[i].startTime);
        clientApp.Stop(Seconds(300.0));

        uint16_t udpPort = udpBasePort + i;

        PacketSinkHelper udpSinkH("ns3::UdpSocketFactory",
            InetSocketAddress(Ipv4Address::GetAny(), udpPort));
        ApplicationContainer udpSink = udpSinkH.Install(wifiStaNodes.Get(i));
        udpSink.Start(Seconds(0.0));
        udpSink.Stop(Seconds(300.0));

        OnOffHelper onoff("ns3::UdpSocketFactory",
            InetSocketAddress(staIfaces.GetAddress(i), udpPort));
        onoff.SetAttribute("DataRate",   DataRateValue(DataRate(udpRate)));
        onoff.SetAttribute("PacketSize", UintegerValue(1024));
        onoff.SetAttribute("OnTime",  StringValue("ns3::ConstantRandomVariable[Constant=1]"));
        onoff.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));
        ApplicationContainer bgApp = onoff.Install(server);
        bgApp.Start(Seconds(startDelay));
        bgApp.Stop(Seconds(300.0));
    }

    Simulator::Stop(Seconds(300.0));
    Simulator::Run();
    Simulator::Destroy();

    std::ofstream tpFile("throughput_c.csv");
    std::ofstream ctFile("completion_c.csv");
    tpFile << "client,throughput_mbps\n";
    ctFile << "client,completion_time_s\n";

    for (uint32_t i = 0; i < N; i++) {
        FlowStats& s = gStats[i];
        double dur = (s.lastRxTime - s.firstRxTime).GetSeconds();
        double tp  = (dur > 0) ? (s.totalBytes * 8.0 / dur / 1e6) : 0;
        double ct  = (s.lastRxTime - s.startTime).GetSeconds();

        tpFile << (i+1) << "," << tp << "\n";
        ctFile << (i+1) << "," << ct << "\n";
    }
    tpFile.close();
    ctFile.close();

    return 0;
}
