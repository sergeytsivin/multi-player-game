#include "Spaceship.h"
#include <cmath>
#include <algorithm>

namespace game {

// Spaceship implementation

Spaceship::Spaceship(const std::string& playerName)
    : m_position(0.0f, 0.0f),
      m_velocity(0.0f, 0.0f),
      m_rotation(0.0f),
      m_mass(100.0f),
      m_thrustPower(200.0f),
      m_rotationSpeed(3.0f),
      m_maxSpeed(300.0f),
      m_drag(0.1f),
      m_health(100.0f),
      m_maxHealth(100.0f),
      m_radius(20.0f),
      m_playerName(playerName),
      m_fireRate(0.5f),
      m_fireTimer(0.0f),
      m_projectileSpeed(500.0f),
      m_projectileDamage(10.0f) {
}

Spaceship::~Spaceship() {
}

void Spaceship::Update(float deltaTime) {
    // Apply drag
    m_velocity *= (1.0f - m_drag * deltaTime);
    
    // Limit speed
    float speed = m_velocity.Length();
    if (speed > m_maxSpeed) {
        m_velocity = m_velocity.Normalized() * m_maxSpeed;
    }
    
    // Update position
    m_position += m_velocity * deltaTime;
    
    // Wrap around screen edges (assuming screen size of 1280x720)
    const float screenWidth = 1280.0f;
    const float screenHeight = 720.0f;
    
    if (m_position.x < 0) m_position.x += screenWidth;
    if (m_position.x >= screenWidth) m_position.x -= screenWidth;
    if (m_position.y < 0) m_position.y += screenHeight;
    if (m_position.y >= screenHeight) m_position.y -= screenHeight;
    
    // Update fire timer
    if (m_fireTimer > 0.0f) {
        m_fireTimer -= deltaTime;
    }
}

void Spaceship::ApplyThrust(float amount) {
    // Calculate thrust vector based on rotation
    Vector2D thrustDir = GetForwardDirection();
    
    // Apply thrust
    Vector2D thrust = thrustDir * (m_thrustPower * amount);
    m_velocity += thrust / m_mass;
}

void Spaceship::Rotate(float amount) {
    // Apply rotation
    m_rotation += m_rotationSpeed * amount;
    
    // Normalize rotation to [0, 2π)
    const float TWO_PI = 6.28318530718f;
    while (m_rotation < 0) m_rotation += TWO_PI;
    while (m_rotation >= TWO_PI) m_rotation -= TWO_PI;
}

std::shared_ptr<Projectile> Spaceship::Fire() {
    // Check if we can fire
    if (m_fireTimer > 0.0f) {
        return nullptr;
    }
    
    // Reset fire timer
    m_fireTimer = m_fireRate;
    
    // Calculate projectile position and velocity
    Vector2D direction = GetForwardDirection();
    Vector2D projectilePos = m_position + direction * (m_radius + 5.0f);
    Vector2D projectileVel = direction * m_projectileSpeed + m_velocity * 0.5f;
    
    // Create projectile
    return std::make_shared<Projectile>(projectilePos, projectileVel, m_projectileDamage, m_playerName);
}

void Spaceship::TakeDamage(float amount) {
    m_health -= amount;
    m_health = std::max(0.0f, m_health);
}

bool Spaceship::IsDestroyed() const {
    return m_health <= 0.0f;
}

bool Spaceship::CollidesWith(const Spaceship& other) const {
    // Simple circle collision
    float distance = Vector2D::Distance(m_position, other.m_position);
    return distance < (m_radius + other.m_radius);
}

Vector2D Spaceship::GetForwardDirection() const {
    // Calculate forward direction based on rotation
    return Vector2D(std::cos(m_rotation), std::sin(m_rotation));
}

// Projectile implementation

Projectile::Projectile(const Vector2D& position, const Vector2D& velocity, float damage, const std::string& ownerName)
    : m_position(position),
      m_velocity(velocity),
      m_damage(damage),
      m_radius(5.0f),
      m_lifetime(2.0f),
      m_ownerName(ownerName) {
}

void Projectile::Update(float deltaTime) {
    // Update position
    m_position += m_velocity * deltaTime;
    
    // Update lifetime
    m_lifetime -= deltaTime;
    
    // Wrap around screen edges (assuming screen size of 1280x720)
    const float screenWidth = 1280.0f;
    const float screenHeight = 720.0f;
    
    if (m_position.x < 0) m_position.x += screenWidth;
    if (m_position.x >= screenWidth) m_position.x -= screenWidth;
    if (m_position.y < 0) m_position.y += screenHeight;
    if (m_position.y >= screenHeight) m_position.y -= screenHeight;
}

bool Projectile::CollidesWith(const Spaceship& spaceship) const {
    // Don't collide with the owner
    if (m_ownerName == spaceship.GetPlayerName()) {
        return false;
    }
    
    // Simple circle collision
    float distance = Vector2D::Distance(m_position, spaceship.GetPosition());
    return distance < (m_radius + spaceship.GetRadius());
}

} // namespace game