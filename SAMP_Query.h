#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <cstring>

class SAMP_Query {
public:
    static struct SAMPServerInfo {
        std::string serverName;
        std::string mapName;
        std::string gameMode;
        std::string language;
        uint16_t currentPlayers;
        uint16_t maxPlayers;
    };
    static void GetSAMPServerInfo(
            const char* ip,
            uint16_t port,
            SAMPServerInfo& outInfo,
            bool& success
    );
}