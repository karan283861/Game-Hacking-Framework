#pragma once

#include <vector>
#include <optional>

#include <Game-Hacking-Framework/game_hacking_framework_core.hpp>
#include <Game-Hacking-Framework/math.hpp>
#include <Game-Hacking-Framework/player.hpp>

namespace game_hacking_framework
{
	class Aimbot : public TickableAndDrawableBase<Aimbot>
	{
		friend class Singleton<Aimbot>;

	protected:
		Aimbot() = default;

	public:
		struct Config
		{
			bool enabled_{true};
			bool enable_auto_aim_{};
			bool enable_aim_assist_{true};
			bool only_show_on_los_{};
			bool target_friendlies_{};
			bool use_custom_ping_{};
			float custom_ping_{};
		} config_{};

		struct Data
		{
			struct AimAssistData
			{
				Vector2D screen_location_{};
			};
			std::vector<AimAssistData> aim_assist_{};
		} data_{};

		struct TickData
		{
		} tick_data_{};

		void TickImpl(void);
		void DrawImpl(void);
		void DrawMenuImpl(void);

		void EnableAutoAim(void);
		void DisableAutoAim(void);

	private:
		void *auto_aim_target_player_data_object_{};
		Player *FindPlayerClosestToCrosshair(void);
		void TickAutoAim(void);
		void TickAimAssist(void);
	};
}