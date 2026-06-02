#pragma once

#include <string>

#include <Game-Hacking-Framework/math.hpp>
#include <Game-Hacking-Framework/weapon.hpp>

namespace game_hacking_framework
{
	struct Player
	{
		// Is the player valid (i.e. is it alive?)
		bool is_valid_{};
		// Raw data object representing the player, stored from the constructor
		// (e.g. can be player state or player controller depending on the engine/game)
		void *data_object_{};
		// Raw data object representing the internal player data (should be same class type for both Player and Myplayer, just different instances)
		// (e.g Pawn or Character object if the engine is UE)
		void *player_object_{};

		int team_id_ = -1;
		// Center of mass location
		Vector3D location_{};
		// Eye location
		Vector3D eye_{};
		Vector3D velocity_{};
		Vector3D forward_vector_{};

		float height_{};
		float width_{};

		std::string player_name_{};
		float health_percentage_{}; // [0, 1]

		// Incase we want to filter out bots or do something special with them
		bool is_bot_{};

		// Constructor that takes data object (e.g. player state) and extracts necessary information for the framework
		Player(void *data_object);

	protected:
		// Protected default constructor to allow child class MyPlayer to be created without calling constructor (if needed)
		Player() = default;
	};

	struct MyPlayer : Player
	{
		float ping_ms_{};
		Weapon weapon_{nullptr};

		// Constructor that takes data object (e.g. player controller) and extracts necessary information for the framework
		MyPlayer(void *data_object);
	};
}