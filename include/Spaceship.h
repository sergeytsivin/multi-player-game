#pragma once

#include "Vector2D.h"
#include <string>
#include <vector>
#include <memory>

namespace game {

// Forward declarations
class Projectile;

class Spaceship {
public:
    // Constructor and destructor
    Spaceship(const std::string& playerName = "");
    ~Spaceship();
    
    // Update the spaceship state
    void Update(float deltaTime);
    
    // Apply thrust in the current direction
    void ApplyThrust(float amount);
    
    // Rotate the spaceship
    void Rotate(float amount);
    
    // Fire a projectile
    std::shared_ptr<Projectile> Fire();
    
    // Take damage
    void TakeDamage(float amount);
    
    // Check if the spaceship is destroyed
    bool IsDestroyed() const;
    
    // Check if the spaceship collides with another spaceship
    bool CollidesWith(const Spaceship& other) const;
    
    // Getters and setters
    const Vector2D& GetPosition() const { return m_position; }
    void SetPosition(const Vector2D& position) { m_position = position; }
    
    const Vector2D& GetVelocity() const { return m_velocity; }
    void SetVelocity(const Vector2D& velocity) { m_velocity = velocity; }
    
    float GetRotation() const { return m_rotation; }
    void SetRotation(float rotation) { m_rotation = rotation; }
    
    float GetHealth() const { return m_health; }
    void SetHealth(float health) { m_health = health; }
    
    const std::string& GetPlayerName() const { return m_playerName; }
    void SetPlayerName(const std::string& playerName) { m_playerName = playerName; }
    
    float GetRadius() const { return m_radius; }
    
private:
    // Position and movement
    Vector2D m_position;
    Vector2D m_velocity;
    float m_rotation;  // in radians
    
    // Physics properties
    float m_mass;
    float m_thrustPower;
    float m_rotationSpeed;
    float m_maxSpeed;
    float m_drag;
    
    // Game properties
    float m_health;
    float m_maxHealth;
    float m_radius;
    std::string m_playerName;
    
    // Weapon properties
    float m_fireRate;
    float m_fireTimer;
    float m_projectileSpeed;
    float m_projectileDamage;
    
    // Calculate the forward direction vector based on rotation
    Vector2D GetForwardDirection() const;
};

// Projectile class
class Projectile {
public:
    // Constructor
    Projectile(const Vector2D& position, const Vector2D& velocity, float damage, const std::string& ownerName);
    
    // Update the projectile state
    void Update(float deltaTime);
    
    // Check if the projectile collides with a spaceship
    bool CollidesWith(const Spaceship& spaceship) const;
    
    // Getters
    const Vector2D& GetPosition() const { return m_position; }
    const Vector2D& GetVelocity() const { return m_velocity; }
    float GetDamage() const { return m_damage; }
    const std::string& GetOwnerName() const { return m_ownerName; }
    float GetRadius() const { return m_radius; }
    float GetLifetime() const { return m_lifetime; }
    bool IsExpired() const { return m_lifetime <= 0.0f; }
    
private:
    Vector2D m_position;
    Vector2D m_velocity;
    float m_damage;
    float m_radius;
    float m_lifetime;
    std::string m_ownerName;
};

} // namespace game