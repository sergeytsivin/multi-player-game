#include "GameEngine.h"
#include <iostream>
#include <algorithm>
#include <cstring>

namespace game {

// Static constants
const float GameEngine::STATE_BROADCAST_INTERVAL = 0.05f; // 50ms (20 updates per second)

// Constructor
GameEngine::GameEngine()
    : m_thrustForward(false),
      m_thrustBackward(false),
      m_rotateLeft(false),
      m_rotateRight(false),
      m_fire(false),
      m_stateBroadcastTimer(0.0f) {
}

// Destructor
GameEngine::~GameEngine() {
    Stop();
}

// Initialize the game engine
bool GameEngine::Initialize(const std::string& playerName, int port) {
    // Create local player
    m_localPlayer = std::make_shared<Spaceship>(playerName);
    
    // Initialize random position and rotation
    float screenWidth = 1280.0f;
    float screenHeight = 720.0f;
    
    m_localPlayer->SetPosition(Vector2D(
        static_cast<float>(rand() % static_cast<int>(screenWidth)),
        static_cast<float>(rand() % static_cast<int>(screenHeight))
    ));
    
    m_localPlayer->SetRotation(static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * 6.28318f);
    
    // Initialize network
    m_network = std::make_unique<network::P2PNetwork>();
    
    if (!m_network->Initialize(port, playerName)) {
        std::cerr << "Failed to initialize network" << std::endl;
        return false;
    }
    
    // Set network callbacks
    m_network->SetMessageReceivedCallback([this](const network::Peer& peer, network::MessageType type, const std::vector<uint8_t>& data) {
        OnMessageReceived(peer, type, data);
    });
    
    m_network->SetPeerStatusCallback([this](const network::Peer& peer, bool isConnected) {
        OnPeerStatusChanged(peer, isConnected);
    });
    
    return true;
}

// Start the game
bool GameEngine::Start() {
    if (!m_network->Start()) {
        std::cerr << "Failed to start network" << std::endl;
        return false;
    }
    
    return true;
}

// Stop the game
void GameEngine::Stop() {
    if (m_network) {
        m_network->Stop();
    }
}

// Update the game state
void GameEngine::Update(float deltaTime) {
    std::lock_guard<std::mutex> lock(m_gameStateMutex);
    
    // Process player input
    ProcessPlayerActions();
    
    // Update local player
    m_localPlayer->Update(deltaTime);
    
    // Update remote players
    for (auto& pair : m_remotePlayers) {
        pair.second->Update(deltaTime);
    }
    
    // Update projectiles
    ProcessProjectiles(deltaTime);
    
    // Check collisions
    CheckCollisions();
    
    // Broadcast game state
    m_stateBroadcastTimer -= deltaTime;
    if (m_stateBroadcastTimer <= 0.0f) {
        m_stateBroadcastTimer = STATE_BROADCAST_INTERVAL;
        
        // Serialize and broadcast game state
        std::vector<uint8_t> stateData = SerializeGameState();
        m_network->Broadcast(network::MessageType::GameState, stateData);
    }
    
    // Render game state
    if (m_renderSpaceshipCallback) {
        // Render local player
        m_renderSpaceshipCallback(*m_localPlayer);
        
        // Render remote players
        for (const auto& pair : m_remotePlayers) {
            m_renderSpaceshipCallback(*pair.second);
        }
    }
    
    if (m_renderProjectileCallback) {
        // Render projectiles
        for (const auto& projectile : m_projectiles) {
            m_renderProjectileCallback(*projectile);
        }
    }
}

// Handle player input
void GameEngine::HandleInput(bool thrustForward, bool thrustBackward, bool rotateLeft, bool rotateRight, bool fire) {
    m_thrustForward = thrustForward;
    m_thrustBackward = thrustBackward;
    m_rotateLeft = rotateLeft;
    m_rotateRight = rotateRight;
    m_fire = fire;
}

// Get the local player's spaceship
std::shared_ptr<Spaceship> GameEngine::GetLocalPlayer() const {
    std::lock_guard<std::mutex> lock(m_gameStateMutex);
    return m_localPlayer;
}

// Get all remote players' spaceships
std::vector<std::shared_ptr<Spaceship>> GameEngine::GetRemotePlayers() const {
    std::lock_guard<std::mutex> lock(m_gameStateMutex);
    
    std::vector<std::shared_ptr<Spaceship>> remotePlayers;
    for (const auto& pair : m_remotePlayers) {
        remotePlayers.push_back(pair.second);
    }
    
    return remotePlayers;
}

// Get all projectiles
std::vector<std::shared_ptr<Projectile>> GameEngine::GetProjectiles() const {
    std::lock_guard<std::mutex> lock(m_gameStateMutex);
    return m_projectiles;
}

// Set rendering callbacks
void GameEngine::SetRenderSpaceshipCallback(RenderSpaceshipCallback callback) {
    m_renderSpaceshipCallback = callback;
}

void GameEngine::SetRenderProjectileCallback(RenderProjectileCallback callback) {
    m_renderProjectileCallback = callback;
}

// Network callbacks
void GameEngine::OnMessageReceived(const network::Peer& peer, network::MessageType type, const std::vector<uint8_t>& data) {
    if (type == network::MessageType::GameState) {
        // Deserialize game state
        DeserializeGameState(data);
    }
    else if (type == network::MessageType::PlayerAction) {
        // Process player action (not implemented in this example)
    }
}

void GameEngine::OnPeerStatusChanged(const network::Peer& peer, bool isConnected) {
    std::lock_guard<std::mutex> lock(m_gameStateMutex);
    
    if (isConnected) {
        // Add new remote player
        if (m_remotePlayers.find(peer.name) == m_remotePlayers.end()) {
            auto remotePlayer = std::make_shared<Spaceship>(peer.name);
            m_remotePlayers[peer.name] = remotePlayer;
        }
    }
    else {
        // Remove remote player
        m_remotePlayers.erase(peer.name);
    }
}

// Game state serialization/deserialization
std::vector<uint8_t> GameEngine::SerializeGameState() const {
    GameStateData stateData;
    
    // Add local player data
    GameStateData::PlayerData localPlayerData;
    localPlayerData.name = m_localPlayer->GetPlayerName();
    localPlayerData.position = m_localPlayer->GetPosition();
    localPlayerData.velocity = m_localPlayer->GetVelocity();
    localPlayerData.rotation = m_localPlayer->GetRotation();
    localPlayerData.health = m_localPlayer->GetHealth();
    
    stateData.players.push_back(localPlayerData);
    
    // Add projectile data
    for (const auto& projectile : m_projectiles) {
        if (projectile->GetOwnerName() == m_localPlayer->GetPlayerName()) {
            GameStateData::ProjectileData projectileData;
            projectileData.position = projectile->GetPosition();
            projectileData.velocity = projectile->GetVelocity();
            projectileData.damage = projectile->GetDamage();
            projectileData.ownerName = projectile->GetOwnerName();
            projectileData.lifetime = projectile->GetLifetime();
            
            stateData.projectiles.push_back(projectileData);
        }
    }
    
    // Serialize to binary
    std::vector<uint8_t> result;
    
    // Add player count
    uint8_t playerCount = static_cast<uint8_t>(stateData.players.size());
    result.push_back(playerCount);
    
    // Add player data
    for (const auto& playerData : stateData.players) {
        // Add name length and name
        uint8_t nameLength = static_cast<uint8_t>(playerData.name.size());
        result.push_back(nameLength);
        result.insert(result.end(), playerData.name.begin(), playerData.name.end());
        
        // Add position
        float posX = playerData.position.x;
        float posY = playerData.position.y;
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&posX), reinterpret_cast<uint8_t*>(&posX) + sizeof(float));
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&posY), reinterpret_cast<uint8_t*>(&posY) + sizeof(float));
        
        // Add velocity
        float velX = playerData.velocity.x;
        float velY = playerData.velocity.y;
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&velX), reinterpret_cast<uint8_t*>(&velX) + sizeof(float));
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&velY), reinterpret_cast<uint8_t*>(&velY) + sizeof(float));
        
        // Add rotation
        result.insert(result.end(), reinterpret_cast<const uint8_t*>(&playerData.rotation), 
                     reinterpret_cast<const uint8_t*>(&playerData.rotation) + sizeof(float));
        
        // Add health
        result.insert(result.end(), reinterpret_cast<const uint8_t*>(&playerData.health), 
                     reinterpret_cast<const uint8_t*>(&playerData.health) + sizeof(float));
    }
    
    // Add projectile count
    uint8_t projectileCount = static_cast<uint8_t>(stateData.projectiles.size());
    result.push_back(projectileCount);
    
    // Add projectile data
    for (const auto& projectileData : stateData.projectiles) {
        // Add owner name length and name
        uint8_t nameLength = static_cast<uint8_t>(projectileData.ownerName.size());
        result.push_back(nameLength);
        result.insert(result.end(), projectileData.ownerName.begin(), projectileData.ownerName.end());
        
        // Add position
        float posX = projectileData.position.x;
        float posY = projectileData.position.y;
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&posX), reinterpret_cast<uint8_t*>(&posX) + sizeof(float));
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&posY), reinterpret_cast<uint8_t*>(&posY) + sizeof(float));
        
        // Add velocity
        float velX = projectileData.velocity.x;
        float velY = projectileData.velocity.y;
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&velX), reinterpret_cast<uint8_t*>(&velX) + sizeof(float));
        result.insert(result.end(), reinterpret_cast<uint8_t*>(&velY), reinterpret_cast<uint8_t*>(&velY) + sizeof(float));
        
        // Add damage
        result.insert(result.end(), reinterpret_cast<const uint8_t*>(&projectileData.damage), 
                     reinterpret_cast<const uint8_t*>(&projectileData.damage) + sizeof(float));
        
        // Add lifetime
        result.insert(result.end(), reinterpret_cast<const uint8_t*>(&projectileData.lifetime), 
                     reinterpret_cast<const uint8_t*>(&projectileData.lifetime) + sizeof(float));
    }
    
    return result;
}

void GameEngine::DeserializeGameState(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(m_gameStateMutex);
    
    size_t offset = 0;
    
    // Read player count
    uint8_t playerCount = data[offset++];
    
    // Read player data
    for (uint8_t i = 0; i < playerCount; ++i) {
        // Read name
        uint8_t nameLength = data[offset++];
        std::string playerName(reinterpret_cast<const char*>(&data[offset]), nameLength);
        offset += nameLength;
        
        // Skip local player
        if (playerName == m_localPlayer->GetPlayerName()) {
            // Skip position, velocity, rotation, health
            offset += 4 * sizeof(float) + 2 * sizeof(float);
            continue;
        }
        
        // Read position
        float posX, posY;
        std::memcpy(&posX, &data[offset], sizeof(float));
        offset += sizeof(float);
        std::memcpy(&posY, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Read velocity
        float velX, velY;
        std::memcpy(&velX, &data[offset], sizeof(float));
        offset += sizeof(float);
        std::memcpy(&velY, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Read rotation
        float rotation;
        std::memcpy(&rotation, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Read health
        float health;
        std::memcpy(&health, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Update or create remote player
        auto it = m_remotePlayers.find(playerName);
        if (it != m_remotePlayers.end()) {
            // Update existing player
            it->second->SetPosition(Vector2D(posX, posY));
            it->second->SetVelocity(Vector2D(velX, velY));
            it->second->SetRotation(rotation);
            it->second->SetHealth(health);
        } else {
            // Create new player
            auto remotePlayer = std::make_shared<Spaceship>(playerName);
            remotePlayer->SetPosition(Vector2D(posX, posY));
            remotePlayer->SetVelocity(Vector2D(velX, velY));
            remotePlayer->SetRotation(rotation);
            remotePlayer->SetHealth(health);
            
            m_remotePlayers[playerName] = remotePlayer;
        }
    }
    
    // Read projectile count
    uint8_t projectileCount = data[offset++];
    
    // Temporary list of remote projectiles
    std::vector<std::shared_ptr<Projectile>> remoteProjectiles;
    
    // Read projectile data
    for (uint8_t i = 0; i < projectileCount; ++i) {
        // Read owner name
        uint8_t nameLength = data[offset++];
        std::string ownerName(reinterpret_cast<const char*>(&data[offset]), nameLength);
        offset += nameLength;
        
        // Skip projectiles from local player
        if (ownerName == m_localPlayer->GetPlayerName()) {
            // Skip position, velocity, damage, lifetime
            offset += 6 * sizeof(float);
            continue;
        }
        
        // Read position
        float posX, posY;
        std::memcpy(&posX, &data[offset], sizeof(float));
        offset += sizeof(float);
        std::memcpy(&posY, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Read velocity
        float velX, velY;
        std::memcpy(&velX, &data[offset], sizeof(float));
        offset += sizeof(float);
        std::memcpy(&velY, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Read damage
        float damage;
        std::memcpy(&damage, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Read lifetime
        float lifetime;
        std::memcpy(&lifetime, &data[offset], sizeof(float));
        offset += sizeof(float);
        
        // Create projectile
        auto projectile = std::make_shared<Projectile>(
            Vector2D(posX, posY),
            Vector2D(velX, velY),
            damage,
            ownerName
        );
        
        remoteProjectiles.push_back(projectile);
    }
    
    // Replace remote projectiles
    // Keep local projectiles, remove old remote projectiles, add new remote projectiles
    std::vector<std::shared_ptr<Projectile>> localProjectiles;
    
    for (const auto& projectile : m_projectiles) {
        if (projectile->GetOwnerName() == m_localPlayer->GetPlayerName()) {
            localProjectiles.push_back(projectile);
        }
    }
    
    m_projectiles = localProjectiles;
    m_projectiles.insert(m_projectiles.end(), remoteProjectiles.begin(), remoteProjectiles.end());
}

// Process player actions
void GameEngine::ProcessPlayerActions() {
    // Apply thrust
    if (m_thrustForward) {
        m_localPlayer->ApplyThrust(1.0f);
    }
    
    if (m_thrustBackward) {
        m_localPlayer->ApplyThrust(-0.5f);
    }
    
    // Apply rotation
    if (m_rotateLeft) {
        m_localPlayer->Rotate(-1.0f);
    }
    
    if (m_rotateRight) {
        m_localPlayer->Rotate(1.0f);
    }
    
    // Fire projectile
    if (m_fire) {
        auto projectile = m_localPlayer->Fire();
        if (projectile) {
            m_projectiles.push_back(projectile);
        }
    }
}

// Process projectiles
void GameEngine::ProcessProjectiles(float deltaTime) {
    // Update projectiles
    for (auto& projectile : m_projectiles) {
        projectile->Update(deltaTime);
    }
    
    // Remove expired projectiles
    m_projectiles.erase(
        std::remove_if(m_projectiles.begin(), m_projectiles.end(),
            [](const std::shared_ptr<Projectile>& projectile) {
                return projectile->IsExpired();
            }),
        m_projectiles.end()
    );
}

// Check collisions
void GameEngine::CheckCollisions() {
    // Check projectile-spaceship collisions
    for (auto it = m_projectiles.begin(); it != m_projectiles.end(); ) {
        bool collided = false;
        
        // Check collision with local player
        if ((*it)->CollidesWith(*m_localPlayer)) {
            m_localPlayer->TakeDamage((*it)->GetDamage());
            collided = true;
        }
        
        // Check collision with remote players
        for (auto& pair : m_remotePlayers) {
            if ((*it)->CollidesWith(*pair.second)) {
                pair.second->TakeDamage((*it)->GetDamage());
                collided = true;
                break;
            }
        }
        
        // Remove projectile if it collided
        if (collided) {
            it = m_projectiles.erase(it);
        } else {
            ++it;
        }
    }
    
    // Check spaceship-spaceship collisions
    for (auto& pair : m_remotePlayers) {
        if (m_localPlayer->CollidesWith(*pair.second)) {
            // Simple collision response: push both ships away from each other
            Vector2D direction = m_localPlayer->GetPosition() - pair.second->GetPosition();
            direction.Normalize();
            
            m_localPlayer->SetVelocity(direction * 50.0f);
            pair.second->SetVelocity(direction * -50.0f);
            
            // Apply damage to both ships
            m_localPlayer->TakeDamage(10.0f);
            pair.second->TakeDamage(10.0f);
        }
    }
}

} // namespace game