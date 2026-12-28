#pragma once
#include <cmath>

typedef struct Vector2Int {
    int x;
    int y;

    Vector2Int(int x = 0, int y = 0) : x(x), y(y) {}

    // cast to Vector2
    operator Vector2() const {
        return { (float)x, (float)y };
    }

    // create from Vector2
    explicit Vector2Int(const Vector2& v) {
        x = static_cast<int>(round(v.x));
        y = static_cast<int>(round(v.y));
    }

    // cast to Vector2Int from Vector2
    Vector2Int& operator=(const Vector2& v) {
        x = static_cast<int>(round(v.x));
        y = static_cast<int>(round(v.y));
        return *this;
    }
} Vector2Int;

