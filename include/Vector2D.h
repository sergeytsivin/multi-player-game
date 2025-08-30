#pragma once

#include <cmath>

namespace game {

class Vector2D {
public:
    // Constructors
    Vector2D() : x(0.0f), y(0.0f) {}
    Vector2D(float x, float y) : x(x), y(y) {}
    
    // Vector operations
    Vector2D operator+(const Vector2D& other) const {
        return Vector2D(x + other.x, y + other.y);
    }
    
    Vector2D operator-(const Vector2D& other) const {
        return Vector2D(x - other.x, y - other.y);
    }
    
    Vector2D operator*(float scalar) const {
        return Vector2D(x * scalar, y * scalar);
    }
    
    Vector2D operator/(float scalar) const {
        if (scalar != 0.0f) {
            return Vector2D(x / scalar, y / scalar);
        }
        return *this;
    }
    
    // Compound assignment operators
    Vector2D& operator+=(const Vector2D& other) {
        x += other.x;
        y += other.y;
        return *this;
    }
    
    Vector2D& operator-=(const Vector2D& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    
    Vector2D& operator*=(float scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }
    
    Vector2D& operator/=(float scalar) {
        if (scalar != 0.0f) {
            x /= scalar;
            y /= scalar;
        }
        return *this;
    }
    
    // Vector operations
    float Length() const {
        return std::sqrt(x * x + y * y);
    }
    
    float LengthSquared() const {
        return x * x + y * y;
    }
    
    void Normalize() {
        float length = Length();
        if (length > 0.0f) {
            x /= length;
            y /= length;
        }
    }
    
    Vector2D Normalized() const {
        Vector2D result = *this;
        result.Normalize();
        return result;
    }
    
    float Dot(const Vector2D& other) const {
        return x * other.x + y * other.y;
    }
    
    float Cross(const Vector2D& other) const {
        return x * other.y - y * other.x;
    }
    
    // Distance between two vectors
    static float Distance(const Vector2D& a, const Vector2D& b) {
        return (b - a).Length();
    }
    
    // Linear interpolation between two vectors
    static Vector2D Lerp(const Vector2D& a, const Vector2D& b, float t) {
        return a + (b - a) * t;
    }
    
    // Public members
    float x;
    float y;
};

// Non-member operator overloads
inline Vector2D operator*(float scalar, const Vector2D& vector) {
    return vector * scalar;
}

} // namespace game