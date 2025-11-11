#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/netanim-module.h"

using namespace ns3;

// Trace function to print congestion window changes
static void CwndTracer(uint32_t oldCwnd, uint32_t newCwnd)
{
    std::cout << Simulator::Now().GetSeconds() << "s: cwnd changed from "
              << oldCwnd << " to " << newCwnd << " bytes" << std::endl;
}

int main()
{
    // Nodes
    NodeContainer nodes; nodes.Create(2);

    // Point-to-Point link
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("10ms"));

    NetDeviceContainer devices = p2p.Install(nodes);

    // Internet stack and IP addresses
    InternetStackHelper stack; stack.Install(nodes);
    Ipv4AddressHelper addr;
    addr.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces = addr.Assign(devices);

    // TCP BulkSend application (node 0 -> node 1)
    uint16_t port = 50000;
    BulkSendHelper source("ns3::TcpSocketFactory", InetSocketAddress(interfaces.GetAddress(1), port));
    source.SetAttribute("MaxBytes", UintegerValue(0));
    source.Install(nodes.Get(0)).Start(Seconds(1.0)).Stop(Seconds(20.0));

    PacketSinkHelper sink("ns3::TcpSocketFactory", InetSocketAddress(Ipv4Address::GetAny(), port));
    sink.Install(nodes.Get(1)).Start(Seconds(0.0)).Stop(Seconds(20.0));

    // Enable congestion window tracing
    Ptr<Socket> tcpSocket = Socket::CreateSocket(nodes.Get(0), TcpSocketFactory::GetTypeId());
    tcpSocket->TraceConnectWithoutContext("CongestionWindow", MakeCallback(&CwndTracer));

    // NetAnim visualization
    AnimationInterface anim("tcp-congestion.xml");
    anim.SetConstantPosition(nodes.Get(0), 0, 0);
    anim.SetConstantPosition(nodes.Get(1), 100, 0);

    Simulator::Run();
    Simulator::Destroy();
    return 0;
}