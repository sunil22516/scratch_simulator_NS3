/**
 * Q1 Part (a) — WiFi Topology with Two IP Subnets
 *
 * Topology:
 *   [STA_1] [STA_2] ... [STA_N]
 *         \      |      /
 *          \     |     /           802.11g WiFi (10.1.1.0/24)
 *           [   AP   ]
 *               |
 *           P2P link  500 Mbps, 50 ms  (192.168.1.0/24)
 *               |
 *           [Server]
 *
 * Run: ./ns3 run scratch/Q1/Q1_part_a [--N=3]
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/applications-module.h"
#include "ns3/ipv4-global-routing-helper.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Q1_part_a");

int main(int argc, char* argv[])
{
    uint32_t N = 3;       // number of WiFi clients
    bool verbose = true;

    CommandLine cmd(__FILE__);
    cmd.AddValue("N",       "Number of WiFi client nodes", N);
    cmd.AddValue("verbose", "Enable logging",              verbose);
    cmd.Parse(argc, argv);

    if (verbose) {
        LogComponentEnable("Q1_part_a", LOG_LEVEL_INFO);
    }

    // ── Node creation ────────────────────────────────────────────────────
    NodeContainer wifiStaNodes;
    wifiStaNodes.Create(N);

    NodeContainer wifiApNode;
    wifiApNode.Create(1);

    // P2P: AP (index 0) ↔ Server (index 1)
    NodeContainer p2pNodes;
    p2pNodes.Add(wifiApNode.Get(0));
    p2pNodes.Create(1); // server

    // ── P2P link ─────────────────────────────────────────────────────────
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("500Mbps"));
    p2p.SetChannelAttribute("Delay",   StringValue("50ms"));
    NetDeviceContainer p2pDevices = p2p.Install(p2pNodes);

    // ── WiFi PHY / Channel ───────────────────────────────────────────────
    YansWifiChannelHelper channel = YansWifiChannelHelper::Default();
    YansWifiPhyHelper      phy;
    phy.SetChannel(channel.Create());

    // Fixed MCS — 802.11g @ 54 Mbps
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",    StringValue("ErpOfdmRate54Mbps"),
                                 "ControlMode", StringValue("ErpOfdmRate6Mbps"));

    // ── WiFi MAC ─────────────────────────────────────────────────────────
    WifiMacHelper mac;
    Ssid ssid = Ssid("A2-Q1");

    mac.SetType("ns3::StaWifiMac",
                "Ssid",            SsidValue(ssid),
                "ActiveProbing",   BooleanValue(false));
    NetDeviceContainer staDevices = wifi.Install(phy, mac, wifiStaNodes);

    mac.SetType("ns3::ApWifiMac",
                "Ssid", SsidValue(ssid));
    NetDeviceContainer apDevices = wifi.Install(phy, mac, wifiApNode);

    // ── Mobility — all nodes static ──────────────────────────────────────
    MobilityHelper mobility;
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(wifiApNode);
    mobility.Install(wifiStaNodes);
    mobility.Install(p2pNodes.Get(1)); // server

    // ── Internet stack ───────────────────────────────────────────────────
    InternetStackHelper stack;
    stack.Install(wifiApNode);
    stack.Install(wifiStaNodes);
    stack.Install(p2pNodes.Get(1)); // server

    // ── IP address assignment ────────────────────────────────────────────
    Ipv4AddressHelper address;

    // P2P network: 192.168.1.0/24
    address.SetBase("192.168.1.0", "255.255.255.0");
    Ipv4InterfaceContainer p2pIfaces = address.Assign(p2pDevices);

    // WiFi network: 10.1.1.0/24
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer staIfaces = address.Assign(staDevices);
    Ipv4InterfaceContainer apIface  = address.Assign(apDevices);

    // ── Routing ──────────────────────────────────────────────────────────
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // ── Print topology info ──────────────────────────────────────────────
    std::cout << "\n===== Q1(a): Topology Summary =====" << std::endl;
    std::cout << "WiFi network  : 10.1.1.0/24" << std::endl;
    std::cout << "  AP WiFi IP  : " << apIface.GetAddress(0) << std::endl;
    for (uint32_t i = 0; i < N; i++) {
        std::cout << "  STA " << i+1 << " IP   : " << staIfaces.GetAddress(i) << std::endl;
    }
    std::cout << "P2P network   : 192.168.1.0/24" << std::endl;
    std::cout << "  AP P2P IP   : " << p2pIfaces.GetAddress(0) << std::endl;
    std::cout << "  Server IP   : " << p2pIfaces.GetAddress(1) << std::endl;
    std::cout << "P2P DataRate  : 500 Mbps, Delay: 50 ms" << std::endl;
    std::cout << "==================================" << std::endl;

    Simulator::Stop(Seconds(2.0));
    Simulator::Run();
    Simulator::Destroy();

    return 0;
}
