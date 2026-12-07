#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

#pragma pack(push, 1)
struct PcapGlobalHdr {
    uint32_t magic_number;
    uint16_t version_major, version_minor;
    int32_t  thiszone;
    uint32_t sigfigs, snaplen, network;
};

struct PcapPktHdr {
    uint32_t ts_sec, ts_usec, incl_len, orig_len;
};

struct EthHdr {
    uint8_t  dst[6];
    uint8_t  src[6];
    uint16_t ethertype;
};

struct IpHdr {
    uint8_t  ver_ihl;
    uint8_t  tos;
    uint16_t tot_len;
    uint16_t id;
    uint16_t frag_off;
    uint8_t  ttl;
    uint8_t  protocol;
    uint16_t check;
    uint32_t saddr;
    uint32_t daddr;
};

struct TcpHdr {
    uint16_t src_port;
    uint16_t dst_port;
    uint32_t seq;
    uint32_t ack_seq;
    uint8_t  doff_res;
    uint8_t  flags;
    uint16_t window;
    uint16_t check;
    uint16_t urg_ptr;
};

struct UdpHdr {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t len;
    uint16_t check;
};
#pragma pack(pop)

void print_mac(const uint8_t m[6]) {
    for (int i = 0; i < 6; ++i) {
        std::printf("%02X%s", m[i], (i < 5 ? ":" : ""));
    }
}

int main(int argc, char* argv[]) {
    std::string pcap_path = (argc >= 2) ? argv[1] : "capture.pcap";
    std::ifstream ifs(pcap_path, std::ios::binary);
    if (!ifs) {
        std::cerr << "Cannot open PCAP file: " << pcap_path << "\n";
        std::cerr << "Tip: In Wireshark, export capture as 'Wireshark/tcpdump/... - pcap' (*.pcap).\n";
        return 1;
    }

    PcapGlobalHdr ghdr{};
    ifs.read(reinterpret_cast<char*>(&ghdr), sizeof(ghdr));

    int pkt_no = 0;
    PcapPktHdr phdr{};
    while (ifs.read(reinterpret_cast<char*>(&phdr), sizeof(phdr)) && pkt_no < 10) {
        std::vector<uint8_t> pkt(phdr.incl_len);
        ifs.read(reinterpret_cast<char*>(pkt.data()), phdr.incl_len);
        if (pkt.size() < sizeof(EthHdr)) continue;

        ++pkt_no;
        const auto* eth = reinterpret_cast<const EthHdr*>(pkt.data());
        uint16_t etype = ntohs(eth->ethertype);

        std::cout << "\n=== Packet #" << pkt_no << " (" << phdr.incl_len << " bytes) ===\n";
        std::cout << "[1. Ethernet II] Src MAC: "; print_mac(eth->src);
        std::cout << " -> Dst MAC: "; print_mac(eth->dst);
        std::cout << " | EtherType: 0x" << std::hex << etype << std::dec << "\n";

        if (etype == 0x0800 && pkt.size() >= sizeof(EthHdr) + sizeof(IpHdr)) {
            const auto* ip = reinterpret_cast<const IpHdr*>(pkt.data() + sizeof(EthHdr));
            uint8_t ihl = (ip->ver_ihl & 0x0F) * 4;
            char src_ip[INET_ADDRSTRLEN]{}, dst_ip[INET_ADDRSTRLEN]{};
            inet_ntop(AF_INET, &ip->saddr, src_ip, sizeof(src_ip));
            inet_ntop(AF_INET, &ip->daddr, dst_ip, sizeof(dst_ip));

            std::cout << "[2. IPv4] Src: " << src_ip << " -> Dst: " << dst_ip
                      << " | TTL: " << static_cast<int>(ip->ttl)
                      << " | Proto: " << static_cast<int>(ip->protocol)
                      << " | Total Len: " << ntohs(ip->tot_len) << "\n";

            size_t l4_off = sizeof(EthHdr) + ihl;
            if (ip->protocol == 6 && pkt.size() >= l4_off + sizeof(TcpHdr)) {
                const auto* tcp = reinterpret_cast<const TcpHdr*>(pkt.data() + l4_off);
                std::cout << "[3. TCP] Src Port: " << ntohs(tcp->src_port)
                          << " -> Dst Port: " << ntohs(tcp->dst_port)
                          << " | Seq: " << ntohl(tcp->seq)
                          << " | Ack: " << ntohl(tcp->ack_seq)
                          << " | Flags: 0x" << std::hex << static_cast<int>(tcp->flags) << std::dec << "\n";
            } else if (ip->protocol == 17 && pkt.size() >= l4_off + sizeof(UdpHdr)) {
                const auto* udp = reinterpret_cast<const UdpHdr*>(pkt.data() + l4_off);
                std::cout << "[4. UDP] Src Port: " << ntohs(udp->src_port)
                          << " -> Dst Port: " << ntohs(udp->dst_port)
                          << " | Length: " << ntohs(udp->len) << "\n";
            }
        }
    }
    return 0;
}
