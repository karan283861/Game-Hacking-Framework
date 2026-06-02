#include <algorithm>
#include <imgui.h>

#include <Game-Hacking-Framework/esp.hpp>
#include <Game-Hacking-Framework/player.hpp>
#include <Game-Hacking-Framework/bridge.hpp>
#include <Game-Hacking-Framework/globals.hpp>

class ESPVisualSettings : public game_hacking_framework::Singleton<ESPVisualSettings>
{
	friend Singleton<ESPVisualSettings>;

protected:
	ESPVisualSettings() = default;

public:
	ImColor friendly_bounds_colour_{0, 255, 0, 255};
	ImColor enemy_bounds_colour_{255, 0, 0, 255};
	ImColor snaplines_colour_{255, 255, 255, 180};
};

auto &visual_settings{ESPVisualSettings::GetInstance()};

void DrawVerticalHealthBar(const game_hacking_framework::ESP::Data::PlayerESPData &player_esp_data)
{
	auto background_draw_list{ImGui::GetBackgroundDrawList()};
	constexpr float bar_width = 4.0f;
	constexpr float min_bar_height = 20.0f;
	constexpr float max_bar_height = 200.0f;

	float bar_height = abs((player_esp_data.head_screen_location_.y - player_esp_data.screen_location_.y)) * 2; // Height of the player on screen
	bar_height = std::clamp(bar_height, min_bar_height, max_bar_height);
	const float bar_x = player_esp_data.screen_location_.x - bar_height * player_esp_data.width_div_height_ - bar_width;
	const float bar_y = player_esp_data.screen_location_.y - bar_height / 2.0f;

	const auto &hp{player_esp_data.health_percentage_};

	// Background
	background_draw_list->AddRectFilled(ImVec2(bar_x - 1, bar_y - 1),
										ImVec2(bar_x + bar_width + 1, bar_y + bar_height + 1),
										ImColor(0, 0, 0, 200));

	// Foreground — green above 60%, yellow above 30%, red below
	ImColor bar_color{};
	if (hp > 0.6f)
	{
		bar_color = ImColor(50, 205, 50, 255);
	}
	else if (hp > 0.3f)
	{
		bar_color = ImColor(255, 200, 0, 255);
	}
	else
	{
		bar_color = ImColor(220, 50, 50, 255);
	}

	background_draw_list->AddRectFilled(ImVec2(bar_x, bar_y - bar_height * (hp - 1.0f)),
										ImVec2(bar_x + bar_width, bar_y + bar_height),
										bar_color);
}

namespace game_hacking_framework
{
	void ESP::TickImpl(void)
	{
		auto &globals{Globals::GetInstance()};
		auto &my_player{globals.my_player_};
		auto &players{globals.players_};

		if (!config_.enabled_ || !my_player.is_valid_ || players.empty())
		{
			return;
		}

		for (const auto &player : players)
		{
			if (player.is_valid_)
			{
				if (!config_.show_friendlies_ && my_player.team_id_ == player.team_id_)
				{
					continue;
				}

				Data::PlayerESPData data{};
				data.has_los_ = LineOfSight(player);

				if (config_.only_show_on_los_ && !data.has_los_)
				{
					continue;
				}

				if (auto screen_location{Project(player.location_)}, head_screen_location{Project(player.location_ + Vector3D{0, 0, player.height_ / 2})}; screen_location && head_screen_location)
				{
					data.friendly_ = my_player.team_id_ == player.team_id_;
					data.screen_location_ = *screen_location;
					data.name_ = player.player_name_;
					data.health_percentage_ = player.health_percentage_;
					data.head_screen_location_ = *head_screen_location;
					data.width_div_height_ = player.width_ / player.height_;
					data_.player_esp_.push_back(data);
				}
			}
		}
	}

	void ESP::DrawImpl(void)
	{
		auto &globals{Globals::GetInstance()};
		auto background_draw_list{ImGui::GetBackgroundDrawList()};
		for (const auto &player_esp_data : data_.player_esp_)
		{
			background_draw_list->AddText(ImVec2(player_esp_data.screen_location_.x + 10.0f, player_esp_data.screen_location_.y),
										  ImColor(255, 255, 255, 255),
										  player_esp_data.name_.c_str());

			DrawVerticalHealthBar(player_esp_data);

			// Draw a rectangle around the player using head_screen_location_ and screen_location_ to determine the size of the rectangle
			const float height = player_esp_data.head_screen_location_.y - player_esp_data.screen_location_.y;
			const float width = height * player_esp_data.width_div_height_;
			background_draw_list->AddRect(ImVec2(player_esp_data.screen_location_.x - width, player_esp_data.screen_location_.y - height),
										  ImVec2(player_esp_data.screen_location_.x + width, player_esp_data.screen_location_.y + height),
										  player_esp_data.friendly_ ? visual_settings.friendly_bounds_colour_ : visual_settings.enemy_bounds_colour_);

			if (config_.show_snap_lines_ && globals.screen_center_)
			{
				background_draw_list->AddLine(ImVec2(globals.screen_center_->x, globals.screen_center_->y),
											  ImVec2(player_esp_data.screen_location_.x, player_esp_data.screen_location_.y),
											  visual_settings.snaplines_colour_);
			}

			// Draw a dot at screen location just to make sure its centered
			// background_draw_list->AddCircleFilled(ImVec2(player_esp_data.screen_location_.x, player_esp_data.screen_location_.y), 3.0f, ImColor(255, 255, 255, 255));
		}
	}

	void ESP::DrawMenuImpl(void)
	{
		if (ImGui::BeginTabItem("ESP"))
		{
			ImGui::Checkbox("Enabled", &config_.enabled_);
			ImGui::Checkbox("Show friendlies", &config_.show_friendlies_);
			ImGui::Checkbox("Show snap lines", &config_.show_snap_lines_);
			ImGui::Checkbox("Only show on line of sight", &config_.only_show_on_los_);
			ImGui::Separator();
			ImGui::Text("ESP visual settings:");
			ImGui::ColorEdit4("Friendly bounds colour", (float *)&visual_settings.friendly_bounds_colour_);
			ImGui::ColorEdit4("Enemy bounds colour", (float *)&visual_settings.enemy_bounds_colour_);
			ImGui::ColorEdit4("Snaplines colour", (float *)&visual_settings.snaplines_colour_);
			ImGui::EndTabItem();
		}
	}
}