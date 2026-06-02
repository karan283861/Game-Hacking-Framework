#include <imgui.h>

#include <Game-Hacking-Framework/hud.hpp>
#include <Game-Hacking-Framework/globals.hpp>

class HUDVisualSettings : public game_hacking_framework::Singleton<HUDVisualSettings>
{
	friend Singleton<HUDVisualSettings>;

protected:
	HUDVisualSettings() = default;

public:
	float crosshair_length_{15.0f};
	float crosshair_thickness_{3.0f};
	ImColor crosshair_color_{128, 0, 128, 255}; // Purple color
};

auto &visual_settings{HUDVisualSettings::GetInstance()};

namespace game_hacking_framework
{
	void HUD::TickImpl(void)
	{
		auto &globals{Globals::GetInstance()};
		auto &my_player{globals.my_player_};

		data_.ping_ = my_player.ping_ms_;
	}

	void HUD::DrawImpl(void)
	{
		auto &globals{Globals::GetInstance()};
		auto background_draw_list{ImGui::GetBackgroundDrawList()};
		auto font{ImGui::GetFont()};

		if (config_.show_fps_)
		{
			background_draw_list->AddText(font,
										  40.0f,
										  ImVec2(globals.screen_size_->x - 300, 10),
										  ImColor(255, 255, 255, 255),
										  ("FPS: " + std::to_string(static_cast<int>(ImGui::GetIO().Framerate))).c_str());
		}
		if (config_.show_ping_)
		{
			background_draw_list->AddText(font,
										  40.0f,
										  ImVec2(globals.screen_size_->x - 300, 50),
										  ImColor(255, 255, 255, 255),
										  ("PING: " + std::to_string(static_cast<int>(data_.ping_))).c_str());
		}

		if (config_.show_crosshair_)
		{
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(globals.screen_size_->x / 2 - visual_settings.crosshair_length_, globals.screen_size_->y / 2),
													ImVec2(globals.screen_size_->x / 2 + visual_settings.crosshair_length_, globals.screen_size_->y / 2),
													visual_settings.crosshair_color_,
													visual_settings.crosshair_thickness_);
			ImGui::GetBackgroundDrawList()->AddLine(ImVec2(globals.screen_size_->x / 2,
														   globals.screen_size_->y / 2 - visual_settings.crosshair_length_),
													ImVec2(globals.screen_size_->x / 2, globals.screen_size_->y / 2 + visual_settings.crosshair_length_),
													visual_settings.crosshair_color_,
													visual_settings.crosshair_thickness_);
		}
	}

	void HUD::DrawMenuImpl(void)
	{
		if (ImGui::BeginTabItem("HUD"))
		{
			ImGui::Checkbox("Show ping", &config_.show_ping_);
			ImGui::Checkbox("Show FPS", &config_.show_fps_);
			ImGui::Checkbox("Show crosshair", &config_.show_crosshair_);
			ImGui::Separator();
			ImGui::Text("HUD visual settings:");
			if (config_.show_crosshair_)
			{
				ImGui::SliderFloat("Crosshair length", &visual_settings.crosshair_length_, 5.0f, 50.0f);
				ImGui::SliderFloat("Crosshair thickness", &visual_settings.crosshair_thickness_, 1.0f, 10.0f);
				ImGui::ColorEdit4("Crosshair color", (float *)&visual_settings.crosshair_color_);
			}
			ImGui::EndTabItem();
		}
	}
}