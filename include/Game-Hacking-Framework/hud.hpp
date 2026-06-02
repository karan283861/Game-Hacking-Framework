#pragma once

#include <Game-Hacking-Framework/game_hacking_framework.hpp>

namespace game_hacking_framework
{
	class HUD : public TickableAndDrawableBase<HUD>
	{
		friend class Singleton<HUD>;

	protected:
		HUD() = default;

	public:
		struct Config
		{
			bool show_ping_{true};
			bool show_fps_{true};
			bool show_crosshair_{true};
		} config_;

		struct Data
		{
			float ping_{};
		} data_;

		struct TickData
		{
		} tick_data_{};

		void TickImpl(void);
		void DrawImpl(void);
		void DrawMenuImpl(void);
	};
}