# Distributed Chat Server

A cross-platform, multi-client chat server implemented in C using sockets. Perfect for learning about network programming, concurrent systems, and distributed systems concepts.

![Language](https://img.shields.io/badge/language-C-blue.svg)
![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-green.svg)
![License](https://img.shields.io/badge/license-MIT-yellow.svg)

## Features

- **Multi-client support** - Handle multiple simultaneous connections
- **Real-time messaging** - Instant message broadcasting
- **Usernames** - Choose your own nick with `/nick`
- **Chat rooms** - Create and join rooms with `/join`
- **Private messages** - Send DMs with `/msg`
- **User list** - See who's online with `/online` and `/who`
- **Cross-platform** - Works on Windows, Linux, and macOS
- **Color-coded output** - Easy-to-read messages

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                      Server                             │
├─────────────────────────────────────────────────────────┤
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐    │
│  │   Client    │  │    Room     │  │   Message   │    │
│  │  Manager    │  │   Manager   │  │   Router    │    │
│  └─────────────┘  └─────────────┘  └─────────────┘    │
│         │               │               │              │
│         └───────────────┼───────────────┘              │
│                         │                              │
│                    Thread Pool                          │
└─────────────────────────────────────────────────────────┘
                           │
            ┌──────────────┼──────────────┐
            │              │              │
       ┌────┴────┐   ┌────┴────┐   ┌────┴────┐
       │ Client 1 │   │ Client 2 │   │ Client N │
       └─────────┘   └─────────┘   └─────────┘
```

## Quick Start

### Prerequisites

- GCC compiler (or any C99-compatible compiler)
- Make (optional, for build automation)

### Build

```bash
# Clone the repository
git clone https://github.com/yourusername/distributed-chat.git
cd distributed-chat

# Build using make
make

# Or compile manually
gcc -o server/chat_server server/server.c server/client_manager.c server/room_manager.c common/utils.c -lpthread
gcc -o client/chat_client client/client.c common/utils.c -lpthread
```

### Run

**Terminal 1 - Start Server:**
```bash
./server/chat_server 8888
```

**Terminal 2+ - Start Clients:**
```bash
./client/chat_client 127.0.0.1 8888
```

## Commands

| Command | Description |
|---------|-------------|
| `/nick <name>` | Change your username |
| `/join <room>` | Join or create a room |
| `/leave` | Leave current room |
| `/rooms` | List all active rooms |
| `/who` | List users in current room |
| `/online` | List all online users |
| `/msg <user> <message>` | Send private message |
| `/me <action>` | Send action message |
| `/help` | Show available commands |
| `/quit` | Disconnect from server |

## Example Session

```
$ ./chat_client 127.0.0.1 8888
========================================
    Distributed Chat Client
========================================
Connecting to 127.0.0.1:8888...
Connected!
========================================

[SERVER] Welcome to the chat server!
[SERVER] Your default nickname is: Guest42
[SERVER] Type /help for available commands.

[JOIN] Alice has joined the server
[JOIN] Bob has joined the server

Alice> /nick Alice
[SERVER] Username changed to Alice
Alice> /join #general
[SERVER] Joined room #general
[JOIN] Alice has joined #general
Alice> Hello everyone!
[#general] Alice: Hello everyone!

Bob> /nick Bob
[SERVER] Username changed to Bob
Bob> Hey Alice!
[#general] Bob: Hey Alice!

Alice> /msg Bob Private message here
[PM to Bob] Private message here

Alice> /rooms
[ROOMS] #general (2 users)

Alice> /quit
[SERVER] Goodbye!
Disconnected.
```

## Project Structure

```
distributed-chat/
├── server/
│   ├── server.c          # Main server logic
│   ├── server.h          # Server header
│   ├── client_manager.c  # Client connection management
│   ├── client_manager.h
│   ├── room_manager.c    # Chat room management
│   ├── room_manager.h
│   └── Makefile
├── client/
│   ├── client.c          # Main client logic
│   ├── client.h
│   └── Makefile
├── common/
│   ├── protocol.h        # Message protocol definitions
│   ├── utils.c           # Cross-platform utilities
│   └── utils.h
├── Makefile              # Root Makefile
├── README.md
└── .gitignore
```

## Technical Details

### Protocol

Messages use a simple text-based protocol:
```
[TYPE:LENGTH]payload\n
```

### Thread Model

- **Server**: One thread per client connection
- **Client**: Two threads (send + receive)

### Cross-Platform Support

- Windows: Winsock2 API
- Linux/macOS: POSIX sockets
- Automatic platform detection via preprocessor

## Learning Points

This project demonstrates:

- **Socket programming** - TCP client-server architecture
- **Concurrent programming** - Thread management and synchronization
- **Network protocols** - Custom message format design
- **Data structures** - Linked lists, hash tables for client/room management
- **Cross-platform development** - Conditional compilation and abstractions
- **Memory management** - Proper allocation and cleanup
- **Error handling** - Robust error recovery

## Future Enhancements

- [ ] Message history and replay
- [ ] File transfer support
- [ ] End-to-end encryption
- [ ] Web-based client (WebSocket)
- [ ] User authentication
- [ ] Rate limiting
- [ ] Logging system

## Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- Inspired by classic IRC clients
- Built as a learning project for distributed systems
- Thanks to the open-source community
