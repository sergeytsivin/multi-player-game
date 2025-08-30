#pragma once

#include "Spaceship.h"
#include "P2PNetwork.h"
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <functional>

namespace game {

// Game state serialization/deserialization
struct GameStateData {
    // Player data
    struct PlayerData {
        std::string name;
        Vector2D position;
        Vector2D velocity;
        float rotation;
        float health;
    };
    
    // Projectile data
    struct ProjectileData {
        Vector2D position;
        Vector2D velocity;
        float damage;
        std::string ownerName;
        float lifetime;
    };
    
    std::vector<PlayerData> players;
    std::vector<ProjectileData> projectiles;
};

// Game engine class
class GameEngine {
public:
    // Constructor and destructor
    GameEngine();
    ~GameEngine();
    
    // Initialize the game engine
    bool Initialize(const std::string& playerName, int port);
    
    // Start and stop the game
    bool Start();
    void Stop();
    
    // Update the game state
    void Update(float deltaTime);
    
    // Handle player input
    void HandleInput(bool thrustForward, bool thrustBackward, bool rotateLeft, bool rotateRight, bool fire);
    
    // Get the local player's spaceship
    std::shared_ptr<Spaceship> GetLocalPlayer() const;
    
    // Get all remote players' spaceships
    std::vector<std::shared_ptr<Spaceship>> GetRemotePlayers() const;
    
    // Get all projectiles
    std::vector<std::shared_ptr<Projectile>> GetProjectiles() const;
    
    // Set rendering callbacks
    using RenderSpaceshipCallback = std::function<void(const Spaceship&)>;
    using RenderProjectileCallback = std::function<void(const Projectile&)>;
    
    void SetRenderSpaceshipCallback(RenderSpaceshipCallback callback);
    void SetRenderProjectileCallback(RenderProjectileCallback callback);
    
private:
    // Network callbacks
    void OnMessageReceived(const network::Peer& peer, network::MessageType type, const std::vector<uint8_t>& data);
    void OnPeerStatusChanged(const network::Peer& peer, bool isConnected);
    
    // Game state serialization/deserialization
    std::vector<uint8_t> SerializeGameState() const;
    void DeserializeGameState(const std::vector<uint8_t>& data);
    
    // Process game logic
    void ProcessPlayerActions();
    void ProcessProjectiles(float deltaTime);
    void CheckCollisions();
    
    // Network
    std::unique_ptr<network::P2PNetwork> m_network;
    
    // Game state
    std::shared_ptr<Spaceship> m_localPlayer;
    std::map<std::string, std::shared_ptr<Spaceship>> m_remotePlayers;
    std::vector<std::shared_ptr<Projectile>> m_projectiles;
    
    // Input state
    bool m_thrustForward;
    bool m_thrustBackward;
    bool m_rotateLeft;
    bool m_rotateRight;
    bool m_fire;
    
    // Synchronization
    mutable std::mutex m_gameStateMutex;
    
    // Rendering callbacks
    RenderSpaceshipCallback m_renderSpaceshipCallback;
    RenderProjectileCallback m_renderProjectileCallback;
    
    // Game state broadcast interval
    float m_stateBroadcastTimer;
    static const float STATE_BROADCAST_INTERVAL;
};

} // namespace game