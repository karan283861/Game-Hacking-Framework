#pragma once

#include <vector>
#include <optional>
#include <mutex>
#include <memory>

#include <Game-Hacking-Framework/math.hpp>
#include <Game-Hacking-Framework/player.hpp>
#include "game_hacking_framework_core.hpp"

namespace game_hacking_framework
{
	// Globals for use within and outside of the framework
	class Globals : public Singleton<Globals>
	{
		friend class Singleton<Globals>;

	protected:
		Globals() = default;

	public:
		std::recursive_mutex mutex_{};

		bool menu_open_{};
		bool ticked_but_not_drawn_{};
		std::optional<Vector2D> screen_size_{};
		std::optional<Vector2D> screen_center_{};

		MyPlayer my_player_{nullptr};
		std::vector<Player> players_{};

		std::vector<ITickableAndDrawable *> custom_tickable_and_drawables{};

		void Invalidate(void)
		{
			my_player_.is_valid_ = false;
			players_.clear();
		}
	};
}