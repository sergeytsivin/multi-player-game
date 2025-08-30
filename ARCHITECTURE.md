# Multi-Player Space Game - Architecture Documentation

## Overview

This is a peer-to-peer multiplayer space game built in C++ using SFML for graphics and custom networking components. Players control spaceships in a shared game world, can move around, shoot projectiles, and interact with other players over a local network.

## High-Level Architecture

The application follows a modular architecture with clear separation of concerns:

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Main Entry    │    │   Game Engine   │    │   P2P Network   │
│     Point       │───▶│                 │───▶│                 │
│   (main.cpp)    │    │  Core Game      │    │   Networking    │
└─────────────────┘    │     Logic       │    │   & Discovery   │
                       └─────────────────┘    └─────────────────┘
                                │                        │
                                ▼                        ▼
                       ┌─────────────────┐    ┌─────────────────┐
                       │   Game Objects  │    │     Socket      │
                       │                 │    │                 │
                       │ • Spaceship     │    │  Low-level      │
                       │ • Projectile    │    │  Network I/O    │
                       │ • Player        │    │                 │
                       └─────────────────┘    └─────────────────┘
```

## Core Components

### 1. Main Entry Point (`main.cpp`)

**Purpose**: Application bootstrap and rendering loop

**Key Responsibilities**:
- Command-line argument parsing (player name, port)
- SFML window creation and management
- Game engine initialization and lifecycle management
- Input handling (keyboard/mouse events)
- Rendering callbacks setup for spaceships and projectiles
- Main game loop execution

**Relationships**:
- Creates and manages [`GameEngine`](src/GameEngine.cpp:45) instance
- Provides rendering callbacks to GameEngine
- Handles SFML-specific graphics operations

### 2. GameEngine (`GameEngine.h/cpp`)

**Purpose**: Central game logic coordinator and state manager

**Key Responsibilities**:
- Game state management (local and remote players, projectiles)
- Input processing and player action handling
- Game physics updates (movement, collisions, projectile lifecycle)
- Network message serialization/deserialization
- Synchronization between local and networked game states
- Rendering coordination through callbacks

**Key Data Structures**:
- [`m_localPlayer`](include/GameEngine.h:91): Local player's spaceship
- [`m_remotePlayers`](include/GameEngine.h:92): Map of remote players by name
- [`m_projectiles`](include/GameEngine.h:93): Active projectiles in the game
- [`GameStateData`](include/GameEngine.h:14): Serializable game state structure

**Relationships**:
- **Owns** [`P2PNetwork`](include/GameEngine.h:88) for network communication
- **Manages** [`Spaceship`](include/GameEngine.h:91) objects (local and remote players)
- **Manages** [`Projectile`](include/GameEngine.h:93) objects
- **Receives** input from main loop
- **Provides** rendering data through callbacks

### 3. P2PNetwork (`P2PNetwork.h/cpp`)

**Purpose**: Peer-to-peer networking and discovery system

**Key Responsibilities**:
- Local network peer discovery via UDP broadcast
- Message routing between connected peers
- Connection management and peer lifecycle
- Network protocol handling (discovery, game state, player actions)
- Asynchronous network operations in separate thread

**Message Types**:
- [`Discovery`](include/P2PNetwork.h:41): Broadcast to find other players
- [`DiscoveryReply`](include/P2PNetwork.h:42): Response to discovery messages
- [`GameState`](include/P2PNetwork.h:43): Synchronized game state updates
- [`PlayerAction`](include/P2PNetwork.h:44): Real-time player input events
- [`Disconnect`](include/P2PNetwork.h:45): Clean disconnection notification

**Key Data Structures**:
- [`Peer`](include/P2PNetwork.h:16): Represents a connected player
- [`m_peers`](include/P2PNetwork.h:120): Map of active peer connections

**Relationships**:
- **Uses** [`Socket`](include/P2PNetwork.h:113) for low-level network I/O
- **Provides** network services to [`GameEngine`](include/GameEngine.h:88)
- **Manages** peer discovery and connection lifecycle

### 4. Spaceship (`Spaceship.h/cpp`)

**Purpose**: Player entity with physics, combat, and state management

**Key Responsibilities**:
- Physics simulation (position, velocity, rotation, thrust)
- Weapon system (projectile firing with cooldown)
- Health and damage system
- Collision detection with other spaceships
- Player identification and state persistence

**Key Properties**:
- Position, velocity, and rotation for movement
- Health system with damage handling
- Weapon properties (fire rate, projectile characteristics)
- Physics properties (mass, thrust power, drag, max speed)

**Relationships**:
- **Creates** [`Projectile`](include/Spaceship.h:29) objects when firing
- **Managed by** [`GameEngine`](include/GameEngine.h:91-92) as player representations
- **Interacts with** other Spaceship objects for collision detection

### 5. Socket (`Socket.h/cpp`)

**Purpose**: Cross-platform network socket abstraction

**Key Responsibilities**:
- Platform-specific socket operations (Windows/Unix)
- UDP communication for peer-to-peer messaging
- Non-blocking I/O operations
- Error handling and reporting
- Network address resolution

**Relationships**:
- **Used by** [`P2PNetwork`](include/P2PNetwork.h:113) for all network operations
- **Provides** low-level networking primitives

## Component Relationships and Data Flow

### 1. Game Initialization Flow
```
main() → GameEngine::Initialize() → P2PNetwork::Initialize() → Socket::Create()
```

### 2. Network Discovery Flow
```
P2PNetwork::DiscoverPeers() → Socket::SendTo(broadcast) → Remote peers respond → 
P2PNetwork::AddPeer() → GameEngine::OnPeerStatusChanged()
```

### 3. Input Processing Flow
```
main() input handling → GameEngine::HandleInput() → Local Spaceship updates → 
P2PNetwork::Broadcast(PlayerAction) → Remote peers receive actions
```

### 4. Game State Synchronization Flow
```
GameEngine::Update() → GameEngine::SerializeGameState() → 
P2PNetwork::Broadcast(GameState) → Remote GameEngine::DeserializeGameState()
```

### 5. Rendering Flow
```
main() game loop → GameEngine rendering callbacks → 
For each Spaceship/Projectile → SFML rendering operations
```

## Key Design Patterns

### 1. **Observer Pattern**
- GameEngine registers callbacks with P2PNetwork for network events
- Main loop registers rendering callbacks with GameEngine

### 2. **Command Pattern**
- Input handling translates user actions into game commands
- Network messages represent serialized commands/state changes

### 3. **State Synchronization**
- Authoritative local state with periodic broadcast synchronization
- Conflict resolution through timestamp-based updates

### 4. **Component-Based Architecture**
- Clear separation between networking, game logic, and rendering
- Each component has well-defined interfaces and responsibilities

## Network Protocol

### Peer Discovery
1. New player broadcasts [`Discovery`](include/P2PNetwork.h:41) message on local network
2. Existing players respond with [`DiscoveryReply`](include/P2PNetwork.h:42) containing their info
3. Bidirectional peer connections established

### Game State Synchronization
1. Each player maintains authoritative state for their own spaceship
2. Periodic [`GameState`](include/P2PNetwork.h:43) broadcasts share complete world state
3. Real-time [`PlayerAction`](include/P2PNetwork.h:44) messages for immediate input feedback

### Connection Management
- Heartbeat mechanism through periodic discovery messages
- Automatic peer timeout and cleanup
- Graceful disconnection with [`Disconnect`](include/P2PNetwork.h:45) messages

## Threading Model

### Main Thread
- Game logic updates
- Input processing
- Rendering operations
- SFML event handling

### Network Thread
- Asynchronous message processing
- Peer discovery and management
- Socket I/O operations
- Network event callbacks

### Synchronization
- Mutex protection for shared game state
- Thread-safe message queues for network events
- Atomic flags for thread coordination

## Error Handling

### Network Errors
- Socket operation failures handled gracefully
- Peer disconnections detected and cleaned up
- Fallback to local-only mode if network fails

### Game State Errors
- Invalid message data ignored
- Collision detection prevents invalid states
- Health/damage bounds checking

## Performance Considerations

### Network Optimization
- UDP for low-latency communication
- Message batching for efficiency
- Selective state synchronization

### Game Loop Optimization
- Fixed timestep physics updates
- Efficient collision detection
- Minimal memory allocations in hot paths

### Rendering Optimization
- Callback-based rendering to decouple game logic from graphics
- Texture caching and reuse
- Efficient sprite batching through SFML