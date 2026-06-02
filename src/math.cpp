#include <algorithm>
#include <optional>
#include <Game-Hacking-Framework/math.hpp>

// ============================================================================
// Vector2D Implementation
// ============================================================================

// Constructors
Vector2D::Vector2D() : x(0.0f), y(0.0f) {}

Vector2D::Vector2D(float x, float y) : x(x), y(y) {}

// Arithmetic operators
Vector2D Vector2D::operator+(const Vector2D &other) const
{
	return Vector2D(x + other.x, y + other.y);
}

Vector2D Vector2D::operator-(const Vector2D &other) const
{
	return Vector2D(x - other.x, y - other.y);
}

Vector2D Vector2D::operator*(float scalar) const
{
	return Vector2D(x * scalar, y * scalar);
}

Vector2D Vector2D::operator/(float scalar) const
{
	return Vector2D(x / scalar, y / scalar);
}

// Compound assignment operators
Vector2D &Vector2D::operator+=(const Vector2D &other)
{
	x += other.x;
	y += other.y;
	return *this;
}

Vector2D &Vector2D::operator-=(const Vector2D &other)
{
	x -= other.x;
	y -= other.y;
	return *this;
}

Vector2D &Vector2D::operator*=(float scalar)
{
	x *= scalar;
	y *= scalar;
	return *this;
}

Vector2D &Vector2D::operator/=(float scalar)
{
	x /= scalar;
	y /= scalar;
	return *this;
}

// Comparison operators
bool Vector2D::operator==(const Vector2D &other) const
{
	return x == other.x && y == other.y;
}

bool Vector2D::operator!=(const Vector2D &other) const
{
	return !(*this == other);
}

// Unary operators
Vector2D Vector2D::operator-() const
{
	return Vector2D(-x, -y);
}

// Vector operations
float Vector2D::Dot(const Vector2D &other) const
{
	return x * other.x + y * other.y;
}

float Vector2D::Magnitude() const
{
	return std::sqrt(x * x + y * y);
}

float Vector2D::MagnitudeSquared() const
{
	return x * x + y * y;
}

Vector2D Vector2D::Normalize() const
{
	float mag = Magnitude();
	if (mag > 0.0f)
		return *this / mag;
	return Vector2D::Zero();
}

float Vector2D::Distance(const Vector2D &other) const
{
	return (*this - other).Magnitude();
}

float Vector2D::DistanceSquared(const Vector2D &other) const
{
	return (*this - other).MagnitudeSquared();
}

bool Vector2D::IsInFieldOfView(const Vector2D &direction_to_target, float fov_degrees) const
{
	// Normalize both vectors
	Vector2D this_normalized = this->Normalize();
	Vector2D target_normalized = direction_to_target.Normalize();

	if (this_normalized.IsZero() || target_normalized.IsZero())
		return false;

	// Calculate dot product
	float dot_product = this_normalized.Dot(target_normalized);

	// Convert FOV angle to radians and calculate cosine threshold
	// FOV is the full cone angle, so half-angle is fov_degrees / 2
	float half_fov_radians = (fov_degrees / 2.0f) * (3.14159265359f / 180.0f);
	float cos_threshold = std::cos(half_fov_radians);

	// If dot product is greater than threshold, it's in FOV
	return dot_product >= cos_threshold;
}

// Utility
bool Vector2D::IsZero() const
{
	return x == 0.0f && y == 0.0f;
}

bool Vector2D::IsNearlyZero(float epsilon) const
{
	return std::abs(x) < epsilon && std::abs(y) < epsilon;
}

// Static utility functions
Vector2D Vector2D::Zero()
{
	return Vector2D(0.0f, 0.0f);
}

Vector2D Vector2D::One()
{
	return Vector2D(1.0f, 1.0f);
}

Vector2D Vector2D::UnitX()
{
	return Vector2D(1.0f, 0.0f);
}

Vector2D Vector2D::UnitY()
{
	return Vector2D(0.0f, 1.0f);
}

float Vector2D::Dot(const Vector2D &a, const Vector2D &b)
{
	return a.Dot(b);
}

float Vector2D::Distance(const Vector2D &a, const Vector2D &b)
{
	return a.Distance(b);
}

Vector2D Vector2D::Lerp(const Vector2D &a, const Vector2D &b, float t)
{
	return a + (b - a) * t;
}

// Scalar multiplication (scalar * vector)
Vector2D operator*(float scalar, const Vector2D &vec)
{
	return vec * scalar;
}

// ============================================================================
// Vector3D Implementation
// ============================================================================

// Constructors
Vector3D::Vector3D() : x(0.0f), y(0.0f), z(0.0f) {}

Vector3D::Vector3D(float x, float y, float z) : x(x), y(y), z(z) {}

// Arithmetic operators
Vector3D Vector3D::operator+(const Vector3D &other) const
{
	return Vector3D(x + other.x, y + other.y, z + other.z);
}

Vector3D Vector3D::operator-(const Vector3D &other) const
{
	return Vector3D(x - other.x, y - other.y, z - other.z);
}

Vector3D Vector3D::operator*(float scalar) const
{
	return Vector3D(x * scalar, y * scalar, z * scalar);
}

Vector3D Vector3D::operator/(float scalar) const
{
	return Vector3D(x / scalar, y / scalar, z / scalar);
}

// Compound assignment operators
Vector3D &Vector3D::operator+=(const Vector3D &other)
{
	x += other.x;
	y += other.y;
	z += other.z;
	return *this;
}

Vector3D &Vector3D::operator-=(const Vector3D &other)
{
	x -= other.x;
	y -= other.y;
	z -= other.z;
	return *this;
}

Vector3D &Vector3D::operator*=(float scalar)
{
	x *= scalar;
	y *= scalar;
	z *= scalar;
	return *this;
}

Vector3D &Vector3D::operator/=(float scalar)
{
	x /= scalar;
	y /= scalar;
	z /= scalar;
	return *this;
}

// Comparison operators
bool Vector3D::operator==(const Vector3D &other) const
{
	return x == other.x && y == other.y && z == other.z;
}

bool Vector3D::operator!=(const Vector3D &other) const
{
	return !(*this == other);
}

// Unary operators
Vector3D Vector3D::operator-() const
{
	return Vector3D(-x, -y, -z);
}

// Vector operations
float Vector3D::Dot(const Vector3D &other) const
{
	return x * other.x + y * other.y + z * other.z;
}

Vector3D Vector3D::Cross(const Vector3D &other) const
{
	return Vector3D(
		y * other.z - z * other.y,
		z * other.x - x * other.z,
		x * other.y - y * other.x);
}

float Vector3D::Magnitude() const
{
	return std::sqrt(x * x + y * y + z * z);
}

float Vector3D::MagnitudeSquared() const
{
	return x * x + y * y + z * z;
}

Vector3D Vector3D::Normalize() const
{
	float mag = Magnitude();
	if (mag > 0.0f)
		return *this / mag;
	return Vector3D::Zero();
}

float Vector3D::Distance(const Vector3D &other) const
{
	return (*this - other).Magnitude();
}

float Vector3D::DistanceSquared(const Vector3D &other) const
{
	return (*this - other).MagnitudeSquared();
}

bool Vector3D::IsInFieldOfView(const Vector3D &direction_to_target, float fov_degrees) const
{
	// Normalize both vectors
	Vector3D this_normalized = this->Normalize();
	Vector3D target_normalized = direction_to_target.Normalize();

	if (this_normalized.IsZero() || target_normalized.IsZero())
		return false;

	// Calculate dot product
	float dot_product = this_normalized.Dot(target_normalized);

	// Convert FOV angle to radians and calculate cosine threshold
	// FOV is the full cone angle, so half-angle is fov_degrees / 2
	float half_fov_radians = (fov_degrees / 2.0f) * (3.14159265359f / 180.0f);
	float cos_threshold = std::cos(half_fov_radians);

	// If dot product is greater than threshold, it's in FOV
	return dot_product >= cos_threshold;
}

// Utility
bool Vector3D::IsZero() const
{
	return x == 0.0f && y == 0.0f && z == 0.0f;
}

bool Vector3D::IsNearlyZero(float epsilon) const
{
	return std::abs(x) < epsilon && std::abs(y) < epsilon && std::abs(z) < epsilon;
}

Vector2D Vector3D::ToVector2D() const
{
	return Vector2D(x, y);
}

// Static utility functions
Vector3D Vector3D::Zero()
{
	return Vector3D(0.0f, 0.0f, 0.0f);
}

Vector3D Vector3D::One()
{
	return Vector3D(1.0f, 1.0f, 1.0f);
}

Vector3D Vector3D::UnitX()
{
	return Vector3D(1.0f, 0.0f, 0.0f);
}

Vector3D Vector3D::UnitY()
{
	return Vector3D(0.0f, 1.0f, 0.0f);
}

Vector3D Vector3D::UnitZ()
{
	return Vector3D(0.0f, 0.0f, 1.0f);
}

Vector3D Vector3D::Up()
{
	return Vector3D(0.0f, 0.0f, 1.0f);
}

Vector3D Vector3D::Down()
{
	return Vector3D(0.0f, 0.0f, -1.0f);
}

Vector3D Vector3D::Forward()
{
	return Vector3D(1.0f, 0.0f, 0.0f);
}

Vector3D Vector3D::Backward()
{
	return Vector3D(-1.0f, 0.0f, 0.0f);
}

Vector3D Vector3D::Right()
{
	return Vector3D(0.0f, 1.0f, 0.0f);
}

Vector3D Vector3D::Left()
{
	return Vector3D(0.0f, -1.0f, 0.0f);
}

float Vector3D::Dot(const Vector3D &a, const Vector3D &b)
{
	return a.Dot(b);
}

Vector3D Vector3D::Cross(const Vector3D &a, const Vector3D &b)
{
	return a.Cross(b);
}

float Vector3D::Distance(const Vector3D &a, const Vector3D &b)
{
	return a.Distance(b);
}

Vector3D Vector3D::Lerp(const Vector3D &a, const Vector3D &b, float t)
{
	return a + (b - a) * t;
}

// Scalar multiplication (scalar * vector)
Vector3D operator*(float scalar, const Vector3D &vec)
{
	return vec * scalar;
}

// ============================================================================
// Projectile Prediction
// ============================================================================

std::optional<PredictHitResult> PredictHitPoint(
	const Vector3D &player_location,
	const Vector3D &player_velocity,
	float bullet_speed,
	float bullet_inheritance,
	float bullet_gravity,
	const Vector3D &enemy_location,
	const Vector3D &enemy_velocity)
{
	if (bullet_speed <= 0.0f)
		return std::nullopt;

	// Initial time guess: straight-line distance / bullet speed
	float t = (enemy_location - player_location).Magnitude() / bullet_speed;

	static constexpr int kMaxIterations = 64;
	static constexpr float kConvergenceSeconds = 0.0001f; // ~0.1ms
	static constexpr float kMaxTime = 30.0f;			  // discard solutions > 30s

	auto converged{false};

	for (int i = 0; i < kMaxIterations; ++i)
	{
		// Where the enemy will be when the bullet arrives
		Vector3D predicted_enemy = enemy_location + enemy_velocity * t;

		// Displacement the bullet must cover in time t
		Vector3D disp = predicted_enemy - player_location;

		// Bullet drops 0.5*g*t^2 (Z-up, gravity is downward), so we must aim
		// higher by that amount — equivalently, add it to the required Z travel.
		disp.z += 0.5f * bullet_gravity * t * t;

		// Remove the portion of displacement already covered by the inherited
		// player velocity so only the bullet's own speed drives the travel time.
		disp = disp - player_velocity * (bullet_inheritance * t);

		float new_t = disp.Magnitude() / bullet_speed;

		if (new_t > kMaxTime || !std::isfinite(new_t))
			return std::nullopt;

		if (std::abs(new_t - t) < kConvergenceSeconds)
		{
			converged = true;
			t = new_t;
			break;
		}

		t = new_t;
	}

	if (!converged || t <= 0.0f || t > kMaxTime || !std::isfinite(t))
		return std::nullopt;

	Vector3D hit_point = enemy_location + enemy_velocity * t;

	// Compute the direction to aim so the projectile actually reaches hit_point.
	// The bullet's net displacement = aim_dir * speed * t + inherited_vel * t + gravity_drop.
	// Solving for aim_dir's displacement:
	//   aim_disp = (hit_point - player_location)
	//              - player_velocity * (bullet_inheritance * t)   // inherited portion handled by physics
	//              + Vector3D(0, 0, 0.5 * bullet_gravity * t²)   // compensate for gravity drop (aim higher)
	Vector3D aim_disp = (hit_point - player_location) - player_velocity * (bullet_inheritance * t) + Vector3D(0.0f, 0.0f, 0.5f * bullet_gravity * t * t);

	return PredictHitResult{hit_point, aim_disp.Normalize()};
}