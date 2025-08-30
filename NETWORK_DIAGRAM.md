# Network Communication Diagram

This document contains mermaid diagrams visualizing the peer discovery process and game state communication in the multi-player game.

## Peer Discovery Process

```mermaid
sequenceDiagram
    participant P1 as Player 1<br/>(127.0.0.1:8080)
    participant P2 as Player 2<br/>(192.168.1.100:8080)
    participant P3 as Player 3<br/>(192.168.1.101:8080)
    participant Network as Broadcast Network<br/>(255.255.255.255)

    Note over P1,P3: Initial Network Setup
    P1->>P1: Initialize(8080, "Player1")
    P2->>P2: Initialize(8080, "Player2")
    P3->>P3: Initialize(8080, "Player3")
    
    Note over P1,P3: Peer Discovery Phase
    P1->>Network: Discovery Broadcast<br/>MessageType::Discovery + "Player1"
    P1->>P1: Discovery to localhost (127.0.0.1)
    
    Network-->>P2: Discovery Message Received
    Network-->>P3: Discovery Message Received
    
    P2->>P1: DiscoveryReply<br/>MessageType::DiscoveryReply + "Player2"
    P3->>P1: DiscoveryReply<br/>MessageType::DiscoveryReply + "Player3"
    
    Note over P1: P1 adds P2 and P3 to peer list
    
    P2->>Network: Discovery Broadcast<br/>MessageType::Discovery + "Player2"
    Network-->>P1: Discovery Message Received
    Network-->>P3: Discovery Message Received
    
    P1->>P2: DiscoveryReply<br/>MessageType::DiscoveryReply + "Player1"
    P3->>P2: DiscoveryReply<br/>MessageType::DiscoveryReply + "Player3"
    
    Note over P1,P3: Periodic Discovery (every 5 seconds)
    loop Every 5 seconds
        P1->>Network: Discovery Broadcast
        P2->>Network: Discovery Broadcast
        P3->>Network: Discovery Broadcast
    end
    
    Note over P1,P3: Peer Timeout Check (15 seconds)
    alt Peer timeout detected
        P1->>P1: Remove inactive peers from list
        P1->>P1: Trigger PeerStatusCallback(peer, false)
    end
```

## Game State Communication Flow

```mermaid
sequenceDiagram
    participant GE1 as GameEngine 1
    participant P2P1 as P2PNetwork 1
    participant P2P2 as P2PNetwork 2
    participant P2P3 as P2PNetwork 3
    participant GE2 as GameEngine 2
    participant GE3 as GameEngine 3

    Note over GE1,GE3: Game State Synchronization
    
    GE1->>P2P1: Player Action<br/>(movement, shooting)
    P2P1->>P2P2: SendToPeer()<br/>MessageType::PlayerAction + data
    P2P1->>P2P3: SendToPeer()<br/>MessageType::PlayerAction + data
    
    P2P2->>GE2: MessageReceivedCallback()<br/>(peer, PlayerAction, data)
    P2P3->>GE3: MessageReceivedCallback()<br/>(peer, PlayerAction, data)
    
    Note over GE2,GE3: Process player action and update local state
    
    GE2->>P2P2: Broadcast Game State
    P2P2->>P2P1: Broadcast()<br/>MessageType::GameState + serialized_state
    P2P2->>P2P3: Broadcast()<br/>MessageType::GameState + serialized_state
    
    P2P1->>GE1: MessageReceivedCallback()<br/>(peer, GameState, state_data)
    P2P3->>GE3: MessageReceivedCallback()<br/>(peer, GameState, state_data)
    
    Note over GE1,GE3: Synchronize game state across all clients
```

## Network Architecture Overview

```mermaid
graph TB
    subgraph "Local Network (192.168.1.x)"
        subgraph "Player 1 Node"
            GE1[GameEngine 1]
            P2P1[P2PNetwork 1<br/>Port: 8080]
            S1[UDP Socket 1]
            GE1 <--> P2P1
            P2P1 <--> S1
        end
        
        subgraph "Player 2 Node"
            GE2[GameEngine 2]
            P2P2[P2PNetwork 2<br/>Port: 8080]
            S2[UDP Socket 2]
            GE2 <--> P2P2
            P2P2 <--> S2
        end
        
        subgraph "Player 3 Node"
            GE3[GameEngine 3]
            P2P3[P2PNetwork 3<br/>Port: 8080]
            S3[UDP Socket 3]
            GE3 <--> P2P3
            P2P3 <--> S3
        end
        
        BC[Broadcast Network<br/>255.255.255.255:8080]
        
        S1 <-.-> BC
        S2 <-.-> BC
        S3 <-.-> BC
        
        S1 <--> S2
        S1 <--> S3
        S2 <--> S3
    end
    
    style BC fill:#ffcccc
    style S1 fill:#ccffcc
    style S2 fill:#ccffcc
    style S3 fill:#ccffcc
```

## Message Types and Data Flow

```mermaid
flowchart TD
    Start([Network Start]) --> Init[Initialize Socket<br/>Bind to Port<br/>Enable Broadcast]
    Init --> StartThread[Start Network Thread]
    StartThread --> SendDisc[Send Initial Discovery]
    
    SendDisc --> Loop{Network Loop}
    
    Loop --> CheckMsg[Check Incoming Messages]
    CheckMsg --> HasMsg{Message<br/>Received?}
    
    HasMsg -->|Yes| ProcessMsg[Process Message]
    HasMsg -->|No| CheckTime[Check Discovery Timer]
    
    ProcessMsg --> MsgType{Message Type}
    
    MsgType -->|Discovery| SendReply[Send Discovery Reply<br/>Add Peer to List]
    MsgType -->|DiscoveryReply| AddPeer[Add Peer to List]
    MsgType -->|GameState| ForwardGE[Forward to GameEngine]
    MsgType -->|PlayerAction| ForwardGE
    MsgType -->|Disconnect| RemovePeer[Remove Peer from List]
    
    SendReply --> CheckTime
    AddPeer --> CheckTime
    ForwardGE --> CheckTime
    RemovePeer --> CheckTime
    
    CheckTime --> DiscTime{5 seconds<br/>elapsed?}
    DiscTime -->|Yes| SendDiscovery[Broadcast Discovery Message]
    DiscTime -->|No| CheckTimeout[Check Peer Timeouts]
    
    SendDiscovery --> CheckTimeout
    CheckTimeout --> TimeoutCheck{Peer inactive<br/>for 15 seconds?}
    TimeoutCheck -->|Yes| RemoveTimeout[Remove Timed-out Peers]
    TimeoutCheck -->|No| Sleep[Sleep 10ms]
    
    RemoveTimeout --> Sleep
    Sleep --> Loop
    
    Loop -->|Stop Signal| Cleanup[Send Disconnect<br/>Close Socket<br/>Clear Peers]
    Cleanup --> End([Network Stop])
    
    style Start fill:#90EE90
    style End fill:#FFB6C1
    style Loop fill:#87CEEB
    style MsgType fill:#DDA0DD
```

## Key Network Parameters

- **Discovery Interval**: 5 seconds (periodic peer discovery broadcasts)
- **Peer Timeout**: 15 seconds (remove inactive peers)
- **Network Loop**: 10ms sleep interval (low latency)
- **Port**: Configurable (typically 8080)
- **Protocol**: UDP with broadcast support
- **Message Format**: [MessageType:1byte][Data:variable]

## Message Types

1. **Discovery**: Broadcast message to find peers on local network
2. **DiscoveryReply**: Response to discovery with player name
3. **GameState**: Serialized game state for synchronization
4. **PlayerAction**: Player input events (movement, shooting)
5. **Disconnect**: Graceful peer disconnection notification