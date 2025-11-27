#include "SAMP_Query.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <cstring>


void SAMP_Query::GetSAMPServerInfo(
        const char* ip,
        uint16_t port,
        SAMP_Query::SAMPServerInfo& outInfo,
        bool& success
) {
    success = false;
    
    // Initialize output
    outInfo.serverName.clear();
    outInfo.mapName.clear();
    outInfo.gameMode.clear();
    outInfo.language.clear();
    outInfo.currentPlayers = 0;
    outInfo.maxPlayers = 0;
    
    // Create UDP socket
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        //printf("SAMPQuery_API: Socket creation failed: %s"), strerror(errno);
        return;
    }

    // Set receive timeout
    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) < 0) {
        //printf("SAMPQuery_API: setsockopt failed: %s", strerror(errno));
        close(sock);
        return;
    }

    // Setup server address
    struct sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &serverAddr.sin_addr) <= 0) {
        //printf("SAMPQuery_API: Invalid IP address: %s", ip);
        close(sock);
        return;
    }

    uint8_t queryPacket[11];
    memcpy(queryPacket, "SAMP", 4);
    
    in_addr addr;
    if (inet_pton(AF_INET, ip, &addr) <= 0) {
        //printf("SAMPQuery_API: Failed to convert IP");
        close(sock);
        return;
    }
    
    memcpy(queryPacket + 4, &addr.s_addr, 4);
    
    queryPacket[8] = (uint8_t)(port & 0xFF);
    queryPacket[9] = (uint8_t)((port >> 8) & 0xFF);
    queryPacket[10] = 'i'; // Opcode for server info

    // Send query packet
    ssize_t sent = sendto(sock, queryPacket, sizeof(queryPacket), 0,
                          (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    if (sent != sizeof(queryPacket)) {
        //printf("SAMPQuery_API: Failed to send query packet: %s", strerror(errno));
        close(sock);
        return;
    }

    uint8_t buffer[2048];
    socklen_t fromLen = sizeof(serverAddr);
    ssize_t recvLen = recvfrom(sock, (char*)buffer, sizeof(buffer), 0,
                               (struct sockaddr*)&serverAddr, &fromLen);

    if (recvLen < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            //printf("SAMPQuery_API: Timeout waiting for response");
        } else {
            //printf("SAMPQuery_API: recvfrom failed: %s", strerror(errno));
        }
        close(sock);
        return;
    }

    if (recvLen < 11) {
        //printf("SAMPQuery_API: Response too short: %zd bytes", recvLen);
        close(sock);
        return;
    }

    // Check header
    if (memcmp(buffer, "SAMP", 4) != 0) {
        //printf("SAMPQuery_API: Invalid response header");
        close(sock);
        return;
    }

    if (buffer[10] != 'i') {
        //printf("SAMPQuery_API: Invalid opcode: 0x%02X (expected 'i')", buffer[10]);
        close(sock);
        return;
    }

    size_t offset = 11;
    
    if (offset >= (size_t)recvLen) {
        //printf("SAMPQuery_API: Response incomplete (no password byte)");
        close(sock);
        return;
    }
    uint8_t password = buffer[offset++];
    
    if (offset + 4 <= (size_t)recvLen) {
        //printf("SAMPQuery_API: Players bytes at offset %zu: %02X %02X %02X %02X", 
             offset, buffer[offset], buffer[offset+1], buffer[offset+2], buffer[offset+3]);
    }
    
    if (offset + 2 > (size_t)recvLen) {
        //printf("SAMPQuery_API: Response incomplete (no players)");
        close(sock);
        return;
    }
    uint16_t players = (uint16_t)buffer[offset] | ((uint16_t)buffer[offset + 1] << 8);
    offset += 2;
    
    if (offset + 2 > (size_t)recvLen) {
        //printf("SAMPQuery_API: Response incomplete (no max players)");
        close(sock);
        return;
    }
    uint16_t maxPlayers = (uint16_t)buffer[offset] | ((uint16_t)buffer[offset + 1] << 8);
    offset += 2;
    
    //printf("SAMPQuery_API: Parsed players=%d, maxPlayers=%d", players, maxPlayers);

    //printf("SAMPQuery_API: After players - offset=%zu, recvLen=%zd", offset, recvLen);
    if (offset < (size_t)recvLen && offset + 20 <= (size_t)recvLen) {
        //printf("SAMPQuery_API: Next 20 bytes: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
             buffer[offset], buffer[offset+1], buffer[offset+2], buffer[offset+3], buffer[offset+4],
             buffer[offset+5], buffer[offset+6], buffer[offset+7], buffer[offset+8], buffer[offset+9],
             buffer[offset+10], buffer[offset+11], buffer[offset+12], buffer[offset+13], buffer[offset+14],
             buffer[offset+15], buffer[offset+16], buffer[offset+17], buffer[offset+18], buffer[offset+19]);
    }

    auto readString = [&](std::string& out, const char* fieldName) -> bool {
        if ((size_t)recvLen < offset + 4) {
            //printf("SAMPQuery_API: %s: Not enough bytes (need 4 for length, offset=%zu, recvLen=%zd)", 
                 //fieldName, offset, recvLen);
            return false;
        }
        
        uint8_t len = buffer[offset];
        offset += 4;
        
        //printf("SAMPQuery_API: %s: length=%u (from 1 byte), new offset=%zu", fieldName, len, offset);
        
        if (len == 0) {
            out.clear();
            return true;
        }
        
        if ((size_t)recvLen < offset + len) {
            //printf("SAMPQuery_API: %s: Not enough bytes for string (offset=%zu, len=%u, recvLen=%zd)", 
                 //fieldName, offset, len, recvLen);
            return false;
        }
        
        // Read string data
        out.assign((const char*)&buffer[offset], (size_t)len);
        offset += len;
        //printf("SAMPQuery_API: %s: read '%s'", fieldName, out.c_str());
        return true;
    };

    if (!readString(outInfo.serverName, "ServerName")) {
        //printf("SAMPQuery_API: Failed to read server name");
        close(sock);
        return;
    }

    if (!readString(outInfo.gameMode, "GameMode")) {
        //printf("SAMPQuery_API: Failed to read gamemode");
        outInfo.gameMode.clear();
    }
    
    std::string language;
    if (offset < (size_t)recvLen) {
        readString(language, "Language"); // Try to read, but don't fail if missing
    }
    outInfo.language = language;

    outInfo.currentPlayers = (uint16_t)players;
    outInfo.maxPlayers = (uint16_t)maxPlayers;
    outInfo.mapName.clear();

    //printf("SAMPQuery_API: Query successful");
    //printf("SAMPQuery_API: Server Name: %s", outInfo.serverName.c_str());
    //printf("SAMPQuery_API: Game Mode: %s", outInfo.gameMode.c_str());
    //printf("SAMPQuery_API: Players: %d/%d", outInfo.currentPlayers, outInfo.maxPlayers);

    success = true;
    close(sock);
}
