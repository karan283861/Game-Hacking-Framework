#pragma once

#include <vector>
#include <optional>
#include <string>

#include <Game-Hacking-Framework/game_hacking_framework_core.hpp>
#include <Game-Hacking-Framework/math.hpp>

namespace game_hacking_framework
{
	class ESP : public TickableAndDrawableBase<ESP>
	{
		friend class Singleton<ESP>;

	protected:
		ESP() = default;

	public:
		struct Config
		{
			bool enabled_{true};
			bool show_friendlies_{};
			bool show_snap_lines_{true};
			bool only_show_on_los_{};
		} config_;

		struct Data
		{
			struct PlayerESPData
			{
				bool friendly_{};
				Vector2D screen_location_{};
				Vector2D head_screen_location_{};
				float width_div_height_{};
				std::string name_{};
				bool has_los_{};
				float health_percentage_{}; // [0, 1]
			};
			std::vector<PlayerESPData> player_esp_{};
		} data_;

		struct TickData
		{
		} tick_data_{};

		void TickImpl(void);
		void DrawImpl(void);
		void DrawMenuImpl(void);
	};
}