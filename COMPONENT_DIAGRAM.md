# Multi-Player Space Game - Component Relationship Diagram

## System Architecture Overview

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                                MAIN APPLICATION                                 │
│                                  (main.cpp)                                     │
│                                                                                 │
│  • Command-line parsing                                                         │
│  • SFML window management                                                       │
│  • Input handling (keyboard/mouse)                                             │
│  • Rendering loop and callbacks                                                │
│  • Application lifecycle                                                       │
└─────────────────────────┬───────────────────────────────────────────────────────┘
                          │ creates & manages
                          ▼
┌─────────────────────────────────────────────────────────────────────────────────┐
│                              GAME ENGINE                                        │
│                           (GameEngine.h/cpp)                                   │
│                                                                                 │
│  Core Responsibilities:                                                         │
│  • Game state management                    • Physics updates                  │
│  • Input processing                         • Collision detection              │
│  • Player/projectile lifecycle             • State serialization              │
│  • Network message handling                • Rendering coordination            │
│                                                                                 │
│  Key Components:                                                                │
│  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐                │
│  │  Local Player   │  │ Remote Players  │  │   Projectiles   │                │
│  │   (Spaceship)   │  │ Map<Spaceship>  │  │ Vector<Projectile>│               │
│  └─────────────────┘  └─────────────────┘  └─────────────────┘                │
└─────────────────────────┬───────────────────────────────────────────────────────┘
                          │ owns & uses
                          ▼
┌─────────────────────────────────────────────────────────────────────────────────┐
│                            P2P NETWORK                                          │
│                          (P2PNetwork.h/cpp)                                    │
│                                                                                 │
│  Network Responsibilities:                                                      │
│  • Peer discovery (UDP broadcast)          • Message routing                   │
│  • Connection management                   • Protocol handling                 │
│  • Asynchronous networking                 • Peer lifecycle                    │
│                                                                                 │
│  Message Types:                                                                 │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐ ┌─────────────┐              │
│  │  Discovery  │ │ GameState   │ │PlayerAction │ │ Disconnect  │              │
│  │   Broadcast │ │Synchronization│   Events    │ Notification │              │
│  └─────────────┘ └─────────────┘ └─────────────┘ └─────────────┘              │
│                                                                                 │
│  Connected Peers:                                                               │
│  ┌─────────────────────────────────────────────────────────────┐              │
│  │              Map<Peer, Timestamp>                           │              │
│  │  ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐        │              │
│  │  │ Peer A  │  │ Peer B  │  │ Peer C  │  │   ...   │        │              │
│  │  └─────────┘  └─────────┘  └─────────┘  └─────────┘        │              │
│  └─────────────────────────────────────────────────────────────┘              │
└─────────────────────────┬───────────────────────────────────────────────────────┘
                          │ uses for I/O
                          ▼
┌─────────────────────────────────────────────────────────────────────────────────┐
│                               SOCKET                                            │
│                            (Socket.h/cpp)                                      │
│                                                                                 │
│  Low-level Network I/O:                                                         │
│  • Cross-platform socket abstraction       • UDP communication                 │
│  • Non-blocking operations                 • Error handling                    │
│  • Address resolution                      • Platform compatibility            │
│                                                                                 │
│  Platform Support:                                                              │
│  ┌─────────────────┐                      ┌─────────────────┐                 │
│  │    Windows      │                      │   Unix/Linux    │                 │
│  │   (Winsock2)    │                      │  (BSD Sockets)  │                 │
│  └─────────────────┘                      └─────────────────┘                 │
└─────────────────────────────────────────────────────────────────────────────────┘
```

## Game Object Relationships

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                            GAME OBJECTS LAYER                                   │
└─────────────────────────────────────────────────────────────────────────────────┘

                    ┌─────────────────────────────────┐
                    │           SPACESHIP             │
                    │        (Spaceship.h/cpp)       │
                    │                                 │
                    │  Player Entity Properties:      │
                    │  • Position & Movement          │
                    │  • Health & Damage System       │
                    │  • Weapon System                │
                    │  • Physics Simulation           │
                    │  • Collision Detection          │
                    │                                 │
                    │  Represents:                    │
                    │  • Local Player                 │
                    │  • Remote Players               │
                    └─────────────┬───────────────────┘
                                  │ creates when firing
                                  ▼
                    ┌─────────────────────────────────┐
                    │          PROJECTILE             │
                    │        (Spaceship.h/cpp)       │
                    │                                 │
                    │  Projectile Properties:         │
                    │  • Position & Velocity          │
                    │  • Damage Value                 │
                    │  • Owner Information            │
                    │  • Lifetime Management          │
                    │  • Collision Detection          │
                    └─────────────────────────────────┘
```

## Data Flow Diagram

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                              DATA FLOW OVERVIEW                                 │
└─────────────────────────────────────────────────────────────────────────────────┘

1. INPUT PROCESSING FLOW:
   ┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐
   │   Keyboard  │───▶│    Main     │───▶│    Game     │───▶│   Local     │
   │   & Mouse   │    │    Loop     │    │   Engine    │    │  Spaceship  │
   └─────────────┘    └─────────────┘    └─────────────┘    └─────────────┘
                                                │
                                                ▼
                                         ┌─────────────┐
                                         │ P2P Network │
                                         │  Broadcast  │
                                         │ PlayerAction│
                                         └─────────────┘

2. NETWORK SYNCHRONIZATION FLOW:
   ┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐
   │   Remote    │───▶│ P2P Network │───▶│    Game     │───▶│   Remote    │
   │   Player    │    │   Message   │    │   Engine    │    │  Spaceship  │
   │   Action    │    │  Reception  │    │   Update    │    │   Update    │
   └─────────────┘    └─────────────┘    └─────────────┘    └─────────────┘

3. RENDERING FLOW:
   ┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐
   │    Game     │───▶│  Rendering  │───▶│    SFML     │───▶│   Screen    │
   │   Objects   │    │  Callbacks  │    │  Graphics   │    │   Display   │
   │(Spaceships, │    │(Main Loop)  │    │ Operations  │    │             │
   │Projectiles) │    │             │    │             │    │             │
   └─────────────┘    └─────────────┘    └─────────────┘    └─────────────┘

4. PEER DISCOVERY FLOW:
   ┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐
   │    New      │───▶│   Socket    │───▶│   Network   │───▶│  Existing   │
   │   Player    │    │ UDP Broadcast│    │  Discovery  │    │   Players   │
   │  Joins      │    │   Message   │    │   Process   │    │   Respond   │
   └─────────────┘    └─────────────┘    └─────────────┘    └─────────────┘
                                                │
                                                ▼
                                         ┌─────────────┐
                                         │ Peer List   │
                                         │   Updated   │
                                         │ Connections │
                                         │ Established │
                                         └─────────────┘
```

## Component Dependencies

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                           DEPENDENCY HIERARCHY                                  │
└─────────────────────────────────────────────────────────────────────────────────┘

Level 1 (Application Layer):
┌─────────────────┐
│   main.cpp      │ ◄─── Entry point, depends on all other components
└─────────────────┘

Level 2 (Core Game Logic):
┌─────────────────┐
│   GameEngine    │ ◄─── Central coordinator, depends on networking and game objects
└─────────────────┘

Level 3 (Specialized Systems):
┌─────────────────┐    ┌─────────────────┐
│   P2PNetwork    │    │   Spaceship     │ ◄─── Specialized subsystems
└─────────────────┘    └─────────────────┘

Level 4 (Infrastructure):
┌─────────────────┐    ┌─────────────────┐
│     Socket      │    │   Projectile    │ ◄─── Low-level utilities and data structures
└─────────────────┘    └─────────────────┘

External Dependencies:
┌─────────────────┐    ┌─────────────────┐
│      SFML       │    │   Standard      │ ◄─── External libraries
│   (Graphics)    │    │   C++ Library   │
└─────────────────┘    └─────────────────┘
```

## Key Interfaces and Communication

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│                        COMPONENT COMMUNICATION                                  │
└─────────────────────────────────────────────────────────────────────────────────┘

GameEngine ←→ P2PNetwork:
• GameEngine::OnMessageReceived() ←── Network messages
• GameEngine::OnPeerStatusChanged() ←── Peer connections/disconnections
• P2PNetwork::Broadcast() ←── Game state updates
• P2PNetwork::SendToPeer() ←── Targeted messages

GameEngine ←→ Main Loop:
• GameEngine::HandleInput() ←── User input events
• GameEngine::Update() ←── Frame updates
• GameEngine::GetLocalPlayer() ──→ Rendering data
• GameEngine::GetRemotePlayers() ──→ Rendering data
• GameEngine::GetProjectiles() ──→ Rendering data

P2PNetwork ←→ Socket:
• Socket::SendTo() ←── UDP message transmission
• Socket::ReceiveFrom() ──→ Incoming message data
• Socket::SetNonBlocking() ←── Configuration
• Socket error handling ──→ Network error management

GameEngine ←→ Game Objects:
• Spaceship::Update() ←── Physics updates
• Spaceship::Fire() ──→ Projectile creation
• Spaceship::TakeDamage() ←── Combat system
• Projectile::Update() ←── Movement updates
• Collision detection ←→ Object interactions