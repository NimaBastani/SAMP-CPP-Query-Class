# SAMP Query API - C++

A lightweight, header-only C++ library for querying SA:MP (San Andreas Multiplayer) server information using the official SA:MP query protocol.

## Features

- ✅ Query server information (server name, game mode, player count, etc.)
- ✅ Simple and easy-to-use API
- ✅ Header-only implementation (just include the header file)
- ✅ Cross-platform (Linux, macOS, Windows with appropriate socket libraries)
- ✅ No external dependencies (only standard C++ libraries)
- ✅ Timeout support (5 seconds default)

## Requirements

- C++11 or later
- POSIX-compatible socket API (Linux, macOS, or Windows with Winsock2)

## Installation

Simply copy `SAMP_Query.h` and `SAMP_Query.cpp` to your project directory and include the header file.

```cpp
#include "SAMP_Query.h"
```

## Usage

### Basic Example

```cpp
#include "SAMP_Query.h"
#include <iostream>

int main() {
    SAMP_Query::SAMPServerInfo serverInfo;
    bool success = false;
    
    // Query server information
    SAMP_Query::GetSAMPServerInfo("127.0.0.1", 7777, serverInfo, success);
    
    if (success) {
        std::cout << "Server Name: " << serverInfo.serverName << std::endl;
        std::cout << "Game Mode: " << serverInfo.gameMode << std::endl;
        std::cout << "Players: " << (int)serverInfo.currentPlayers 
                  << "/" << (int)serverInfo.maxPlayers << std::endl;
    } else {
        std::cout << "Failed to query server!" << std::endl;
    }
    
    return 0;
}
```

### Compilation

```bash
g++ -std=c++11 main.cpp SAMP_Query.cpp -o samp_query
```

## API Documentation

### `SAMP_Query::GetSAMPServerInfo`

Queries a SA:MP server for information.

**Parameters:**
- `const char* ip` - Server IP address (e.g., "127.0.0.1" or "192.168.1.100")
- `uint16_t port` - Server port (default SA:MP port is 7777)
- `SAMPServerInfo& outInfo` - Output structure that will be filled with server information
- `bool& success` - Reference to a boolean that will be set to `true` if query was successful, `false` otherwise

**Returns:** `void`

### `SAMP_Query::SAMPServerInfo`

Structure containing server information.

**Fields:**
- `std::string serverName` - Server hostname/name
- `std::string gameMode` - Game mode name
- `std::string mapName` - Map name (currently not provided by SA:MP query protocol, always empty)
- `std::string language` - Server language
- `uint16_t currentPlayers` - Current number of players online
- `uint16_t maxPlayers` - Maximum number of players

**Note:** `currentPlayers` and `maxPlayers` are stored as `uint8_t` in the struct, but the actual values can be up to 65535. The implementation reads them as `uint16_t` internally.

## Protocol Details

This library implements the official SA:MP query protocol as documented in the [SA:MP Wiki](https://wiki.sa-mp.com/wiki/Query_Mechanism).

The query packet format:
- 4 bytes: "SAMP" header
- 4 bytes: IP address (network byte order)
- 2 bytes: Port (little-endian)
- 1 byte: Opcode ('i' for server info)

The response contains:
- Password flag (1 byte)
- Current players (2 bytes, little-endian)
- Max players (2 bytes, little-endian)
- Server hostname (variable length string)
- Game mode (variable length string)
- Language (variable length string)

## Error Handling

The function sets `success` to `false` in the following cases:
- Socket creation failure
- Invalid IP address
- Connection timeout (5 seconds)
- Invalid response from server
- Network errors

Always check the `success` parameter before using the server information.

## Example Output

```
Server Name: Alpha RolePlay | SAMP Mobile
Game Mode: A:RP v1.8.1 Android/PC
Players: 0/549
```

## Platform Notes

### Linux/macOS
Works out of the box with standard POSIX sockets.

### Windows
You may need to:
1. Link against `ws2_32.lib`
2. Initialize Winsock with `WSAStartup()` before using the library
3. Use `closesocket()` instead of `close()` (modify the code accordingly)

## License

This project is open source. Feel free to use, modify, and distribute as needed.

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.
