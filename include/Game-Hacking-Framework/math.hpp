#pragma once

#include <cmath>
#include <optional>

// ============================================================================
// Math Library - Vector2D and Vector3D classes with operator overloads
// ============================================================================

// ============================================================================
// Vector2D - 2D Vector Class
// ============================================================================
struct Vector2D
{
	float x, y;

	// Constructors
	Vector2D();
	Vector2D(float x, float y);

	// Arithmetic operators
	Vector2D operator+(const Vector2D &other) const;
	Vector2D operator-(const Vector2D &other) const;
	Vector2D operator*(float scalar) const;
	Vector2D operator/(float scalar) const;

	// Compound assignment operators
	Vector2D &operator+=(const Vector2D &other);
	Vector2D &operator-=(const Vector2D &other);
	Vector2D &operator*=(float scalar);
	Vector2D &operator/=(float scalar);

	// Comparison operators
	bool operator==(const Vector2D &other) const;
	bool operator!=(const Vector2D &other) const;

	// Unary operators
	Vector2D operator-() const;

	// Vector operations
	float Dot(const Vector2D &other) const;
	float Magnitude() const;
	float MagnitudeSquared() const;
	Vector2D Normalize() const;
	float Distance(const Vector2D &other) const;
	float DistanceSquared(const Vector2D &other) const;
	bool IsInFieldOfView(const Vector2D &direction_to_target, float fov_degrees = 90.0f) const;

	// Utility
	bool IsZero() const;
	bool IsNearlyZero(float epsilon = 0.0001f) const;

	// Static utility functions
	static Vector2D Zero();
	static Vector2D One();
	static Vector2D UnitX();
	static Vector2D UnitY();
	static float Dot(const Vector2D &a, const Vector2D &b);
	static float Distance(const Vector2D &a, const Vector2D &b);
	static Vector2D Lerp(const Vector2D &a, const Vector2D &b, float t);
};

// Scalar multiplication (scalar * vector)
Vector2D operator*(float scalar, const Vector2D &vec);

// ============================================================================
// Vector3D - 3D Vector Class
// ============================================================================
struct Vector3D
{
	float x, y, z;

	// Constructors
	Vector3D();
	Vector3D(float x, float y, float z);

	// Arithmetic operators
	Vector3D operator+(const Vector3D &other) const;
	Vector3D operator-(const Vector3D &other) const;
	Vector3D operator*(float scalar) const;
	Vector3D operator/(float scalar) const;

	// Compound assignment operators
	Vector3D &operator+=(const Vector3D &other);
	Vector3D &operator-=(const Vector3D &other);
	Vector3D &operator*=(float scalar);
	Vector3D &operator/=(float scalar);

	// Comparison operators
	bool operator==(const Vector3D &other) const;
	bool operator!=(const Vector3D &other) const;

	// Unary operators
	Vector3D operator-() const;

	// Vector operations
	float Dot(const Vector3D &other) const;
	Vector3D Cross(const Vector3D &other) const;
	float Magnitude() const;
	float MagnitudeSquared() const;
	Vector3D Normalize() const;
	float Distance(const Vector3D &other) const;
	float DistanceSquared(const Vector3D &other) const;
	bool IsInFieldOfView(const Vector3D &direction_to_target, float fov_degrees = 90.0f) const;

	// Utility
	bool IsZero() const;
	bool IsNearlyZero(float epsilon = 0.0001f) const;
	Vector2D ToVector2D() const;

	// Static utility functions
	static Vector3D Zero();
	static Vector3D One();
	static Vector3D UnitX();
	static Vector3D UnitY();
	static Vector3D UnitZ();
	static Vector3D Up();
	static Vector3D Down();
	static Vector3D Forward();
	static Vector3D Backward();
	static Vector3D Right();
	static Vector3D Left();
	static float Dot(const Vector3D &a, const Vector3D &b);
	static Vector3D Cross(const Vector3D &a, const Vector3D &b);
	static float Distance(const Vector3D &a, const Vector3D &b);
	static Vector3D Lerp(const Vector3D &a, const Vector3D &b, float t);
};

// Scalar multiplication (scalar * vector)
Vector3D operator*(float scalar, const Vector3D &vec);

// ============================================================================
// Projectile Prediction
// ============================================================================

struct PredictHitResult
{
	Vector3D hit_point;		// world-space position where the projectile meets the enemy
	Vector3D aim_direction; // normalized direction to aim, gravity-compensated
};

// Predicts where a bullet fired at bullet_speed will intersect a moving enemy,
// accounting for the shooter's velocity being inherited by the bullet and
// downward gravity. Returns hit_point (intercept) and aim_direction (where to
// point the crosshair, elevated to compensate for gravity drop), or std::nullopt
// if no solution converges (e.g. bullet too slow, target moving away faster).
//
// bullet_inheritance : fraction of player_velocity added to bullet velocity [0, 1]
// bullet_gravity     : downward acceleration in Unreal units/s^2 (positive = down)
std::optional<PredictHitResult> PredictHitPoint(
	const Vector3D &player_location,
	const Vector3D &player_velocity,
	float bullet_speed,
	float bullet_inheritance,
	float bullet_gravity,
	const Vector3D &enemy_location,
	const Vector3D &enemy_velocity);