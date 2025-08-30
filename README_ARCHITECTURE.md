# Multi-Player Space Game - Architecture Overview

## Documentation Index

This repository contains comprehensive architecture documentation for the multi-player space game:

1. **[ARCHITECTURE.md](ARCHITECTURE.md)** - Detailed technical documentation
2. **[COMPONENT_DIAGRAM.md](COMPONENT_DIAGRAM.md)** - Visual component relationships and data flow
3. **This file** - Quick overview and navigation guide

## Quick Architecture Summary

### System Overview
This is a **peer-to-peer multiplayer space game** where players control spaceships, move around a shared world, and engage in combat. The architecture emphasizes:

- **Decentralized networking** - No central server required
- **Real-time synchronization** - Low-latency gameplay
- **Modular design** - Clear separation of concerns
- **Cross-platform compatibility** - Works on Windows and Unix systems

### Core Component Relationships

```
Main Application (main.cpp)
    ↓ creates & manages
GameEngine (Central Coordinator)
    ↓ owns & uses
P2PNetwork (Networking Layer)
    ↓ uses for I/O
Socket (Platform Abstraction)
```

### Key Components Explained

| Component | Purpose | Key Responsibilities |
|-----------|---------|---------------------|
| **Main Application** | Entry point & rendering | SFML window management, input handling, rendering loop |
| **GameEngine** | Core game logic | State management, physics, collision detection, network coordination |
| **P2PNetwork** | Networking system | Peer discovery, message routing, connection management |
| **Socket** | Network I/O | Cross-platform UDP communication, error handling |
| **Spaceship** | Player entity | Physics simulation, combat system, player representation |

### Data Flow Overview

1. **Input Processing**: User input → GameEngine → Local spaceship → Network broadcast
2. **Network Sync**: Remote actions → P2PNetwork → GameEngine → Remote spaceship updates
3. **Rendering**: Game objects → Rendering callbacks → SFML graphics → Screen display
4. **Peer Discovery**: New player → UDP broadcast → Existing players respond → Connections established

## Key Design Decisions

### Networking Architecture
- **UDP-based P2P**: Chosen for low latency and simplicity
- **Broadcast discovery**: Automatic peer finding on local networks
- **State synchronization**: Periodic full state broadcasts with real-time action messages

### Game State Management
- **Authoritative local state**: Each player owns their spaceship state
- **Optimistic updates**: Immediate local response with network synchronization
- **Conflict resolution**: Timestamp-based state reconciliation

### Threading Model
- **Main thread**: Game logic, input, rendering
- **Network thread**: Asynchronous I/O operations
- **Mutex synchronization**: Thread-safe shared state access

## Component Dependencies

The system follows a clear dependency hierarchy:

```
Level 1: main.cpp (Application entry point)
Level 2: GameEngine (Core coordinator)
Level 3: P2PNetwork, Spaceship (Specialized systems)
Level 4: Socket, Projectile (Infrastructure & utilities)
External: SFML, Standard C++ Library
```

## Network Protocol

### Message Types
- **Discovery**: Find other players on the network
- **GameState**: Synchronize complete world state
- **PlayerAction**: Real-time input events
- **Disconnect**: Clean disconnection notification

### Communication Pattern
1. **Peer Discovery**: UDP broadcast → responses → connection establishment
2. **Game Sync**: Periodic state broadcasts + real-time action messages
3. **Connection Management**: Heartbeat mechanism + timeout detection

## Getting Started with the Code

### Key Files to Understand
1. **[`src/main.cpp`](src/main.cpp)** - Start here to understand the application flow
2. **[`include/GameEngine.h`](include/GameEngine.h)** - Core game logic interface
3. **[`include/P2PNetwork.h`](include/P2PNetwork.h)** - Networking system interface
4. **[`include/Spaceship.h`](include/Spaceship.h)** - Player entity definition

### Build and Run
```bash
# Build the project
mkdir build && cd build
cmake ..
make

# Run with custom player name and port
./multi-player-game --name "Player1" --port 12345
```

## Architecture Benefits

### Scalability
- **Peer-to-peer**: No server bottleneck
- **Local network**: Optimized for LAN gameplay
- **Modular design**: Easy to extend with new features

### Maintainability
- **Clear interfaces**: Well-defined component boundaries
- **Separation of concerns**: Networking, game logic, and rendering are isolated
- **Cross-platform**: Abstracted platform-specific code

### Performance
- **UDP networking**: Low-latency communication
- **Efficient rendering**: Callback-based graphics updates
- **Optimized game loop**: Fixed timestep physics with variable rendering

## Future Enhancements

The architecture supports several potential improvements:

- **Internet play**: Add NAT traversal and relay servers
- **Game modes**: Team-based gameplay, objectives, power-ups
- **Enhanced graphics**: Particle effects, animations, better assets
- **Persistence**: Player statistics, game history
- **Security**: Message validation, anti-cheat measures

## Technical Specifications

- **Language**: C++17
- **Graphics**: SFML 2.x
- **Networking**: Custom UDP-based P2P protocol
- **Platforms**: Windows (Winsock2), Unix/Linux (BSD sockets)
- **Threading**: std::thread with mutex synchronization
- **Build System**: CMake

---

For detailed technical information, see [ARCHITECTURE.md](ARCHITECTURE.md).
For visual diagrams and data flow, see [COMPONENT_DIAGRAM.md](COMPONENT_DIAGRAM.md).