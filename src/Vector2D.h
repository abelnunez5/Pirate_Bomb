#pragma once
#include <iostream>
#include <cmath>

class Vector2D {
public:
    // Constructors
    Vector2D();
    Vector2D(float x, float y);

    // Getters and Setters
    float getX() const;
    void setX(float x);
    float getY() const;
    void setY(float y);

    // Vector operations
    float magnitude() const;
    Vector2D normalized() const;
    Vector2D operator+(const Vector2D& other) const;
    Vector2D operator-(const Vector2D& other) const;
    Vector2D operator*(float scalar) const;
    Vector2D operator/(float scalar) const;

    bool operator<(const Vector2D& v) const {
        if (x != v.x)
            return x < v.x;
        return y < v.y;
    }

    bool operator>(const Vector2D& v) const {
        if (x != v.x)
            return x > v.x;
        return y > v.y;
    }

    // Output stream operator
    friend std::ostream& operator<<(std::ostream& os, const Vector2D& vec);

    bool operator==(const Vector2D& v) const {
        return x == v.x && y == v.y;
    }

    bool operator!=(const Vector2D& v) const {
        return !(*this == v);
    }

    // Funciones de distancia (necesarias para A*)
    float distanceSquared(const Vector2D& v) const {
        return (x - v.x) * (x - v.x) + (y - v.y) * (y - v.y);
    }

    float distanceEuclidean(const Vector2D& v) const {
        return sqrt(distanceSquared(v));
    }

    int distanceManhattan(const Vector2D& v) const {
        return abs(x - v.x) + abs(y - v.y);
    }

private:
    float x;
    float y;
};
