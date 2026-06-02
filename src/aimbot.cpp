#include <optional>
#include <imgui.h>

#include <Game-Hacking-Framework/aimbot.hpp>
#include <Game-Hacking-Framework/bridge.hpp>
#include <Game-Hacking-Framework/globals.hpp>

class AimbotVisualSettings : public game_hacking_framework::Singleton<AimbotVisualSettings>
{
	friend Singleton<AimbotVisualSettings>;

protected:
	AimbotVisualSettings() = default;

public:
	ImColor aim_assist_colour_{255, 0, 255, 255};
	float aim_assist_circle_radius_{5.0f};
};

auto &visual_settings{AimbotVisualSettings::GetInstance()};

namespace game_hacking_framework
{
	Player *Aimbot::FindPlayerClosestToCrosshair(void)
	{
		auto &globals{Globals::GetInstance()};
		auto screen_center{globals.screen_center_};
		if (!screen_center)
		{
			return nullptr;
		}

		auto &my_player{globals.my_player_};
		auto &players{globals.players_};

		Player *closest_player{};
		std::optional<float> closest_distance{std::nullopt};

		for (auto &player : players)
		{
			if (!config_.target_friendlies_ && my_player.team_id_ == player.team_id_)
			{
				continue;
			}

			if (config_.only_show_on_los_ && !LineOfSight(player))
			{
				continue;
			}

			if (auto screen_location{Project(player.location_)})
			{
				// Calculate distance from screen center
				float distance = screen_center->Distance(*screen_location);

				if (!closest_distance || distance < closest_distance)
				{
					closest_distance = distance;
					closest_player = &player;
				}
			}
		}

		return closest_player;
	}

	void Aimbot::TickAutoAim(void)
	{
		if (!config_.enable_auto_aim_)
		{
			return;
		}

		auto &globals{Globals::GetInstance()};
		auto &my_player{globals.my_player_};
		auto &players{globals.players_};

		// Check if current target is still valid
		bool target_valid = false;
		Player *current_target{};

		if (auto_aim_target_player_data_object_)
		{
			// Find the target in the players list
			for (auto &player : players)
			{
				if (player.data_object_ == auto_aim_target_player_data_object_)
				{
					// Check if target is still alive
					if (player.health_percentage_ > 0.0f)
					{
						target_valid = true;
						current_target = &player;
					}
					break;
				}
			}

			// If no valid target, DON'T select a new one, just disable self
			if (!target_valid)
			{
				DisableAutoAim();
				return;
			}
		}

		if (!current_target)
		{
			// No target, find a new one
			current_target = FindPlayerClosestToCrosshair();
			if (current_target)
			{
				auto_aim_target_player_data_object_ = current_target->data_object_;
			}
			else
			{
				auto_aim_target_player_data_object_ = nullptr;
			}
		}

		if (current_target && my_player.weapon_.is_valid_)
		{
			if (my_player.weapon_.is_hitscan_)
			{
				// For hitscan weapons, just aim directly at the target's current location
				Vector3D aim_direction = (current_target->location_ - my_player.eye_).Normalize();
				AimAtDirection(aim_direction);
			}
			else
			{
				// Extrapolate target position forward by ping to compensate for network latency
				auto ping_in_ms{config_.use_custom_ping_ ? config_.custom_ping_ : my_player.ping_ms_};
				Vector3D compensated_target_pos = current_target->location_ + (current_target->velocity_ * ping_in_ms / 1000.0f);

				// Calculate predictive aim (with gravity)
				auto aim_result = PredictHitPoint(
					my_player.eye_,
					my_player.velocity_,
					my_player.weapon_.speed_,
					my_player.weapon_.inheritance_,
					my_player.weapon_.gravity_,
					compensated_target_pos,
					current_target->velocity_);

				if (aim_result)
				{
					// Apply the calculated aim direction
					AimAtDirection(aim_result->aim_direction);
				}
				else
				{
					// Can't hit this target
					// Optionally, could disable auto-aim here
				}
			}
		}
		else
		{
			// No target found, or we don't have a valid weapon, disable auto-aim
			DisableAutoAim();
		}
	}

	void Aimbot::TickAimAssist(void)
	{
		if (!config_.enable_aim_assist_)
		{
			return;
		}

		auto &globals{Globals::GetInstance()};
		auto &my_player{globals.my_player_};
		auto &players{globals.players_};

		if (!my_player.weapon_.is_valid_ || my_player.weapon_.is_hitscan_)
		{
			return;
		}

		for (const auto &player : players)
		{
			if (!config_.target_friendlies_ && my_player.team_id_ == player.team_id_)
			{
				continue;
			}

			if (config_.only_show_on_los_ && !LineOfSight(player))
			{
				continue;
			}

			// Extrapolate target position forward by ping to compensate for network latency
			auto ping_in_ms{config_.use_custom_ping_ ? config_.custom_ping_ : my_player.ping_ms_};
			Vector3D compensated_target_pos = player.location_ + (player.velocity_ * ping_in_ms / 1000.0f);

			// Calculate predictive aim (with gravity)
			auto aim_result = PredictHitPoint(
				my_player.eye_,
				my_player.velocity_,
				my_player.weapon_.speed_,
				my_player.weapon_.inheritance_,
				my_player.weapon_.gravity_,
				compensated_target_pos,
				player.velocity_);

			if (aim_result)
			{
				if (auto screen_location{Project(my_player.eye_ + (aim_result->aim_direction * 10000))})
				{
					Data::AimAssistData data{};
					data.screen_location_ = *screen_location;
					data_.aim_assist_.push_back(data);
				}
			}
		}
	}

	void Aimbot::EnableAutoAim(void)
	{
		std::lock_guard<std::recursive_mutex> lock(mutex_);
		config_.enable_auto_aim_ = true;
		auto_aim_target_player_data_object_ = nullptr;
	}

	void Aimbot::DisableAutoAim(void)
	{
		std::lock_guard<std::recursive_mutex> lock(mutex_);
		config_.enable_auto_aim_ = false;
		auto_aim_target_player_data_object_ = nullptr;
	}

	void Aimbot::TickImpl(void)
	{
		auto &globals{Globals::GetInstance()};
		auto &my_player{globals.my_player_};
		auto &players{globals.players_};

		if (!config_.enabled_ || !my_player.is_valid_ || players.empty())
		{
			return;
		}

		TickAimAssist();
		TickAutoAim();
	}

	void Aimbot::DrawImpl(void)
	{
		auto background_draw_list{ImGui::GetBackgroundDrawList()};
		for (const auto &aim_assist_data : data_.aim_assist_)
		{
			background_draw_list->AddCircleFilled(ImVec2(aim_assist_data.screen_location_.x, aim_assist_data.screen_location_.y),
												  visual_settings.aim_assist_circle_radius_,
												  visual_settings.aim_assist_colour_);
		}
	}

	void Aimbot::DrawMenuImpl(void)
	{
		if (ImGui::BeginTabItem("Aimbot"))
		{
			ImGui::Checkbox("Enabled", &config_.enabled_);
			ImGui::Checkbox("Enable aim assist", &config_.enable_aim_assist_);
			ImGui::Checkbox("Target friendlies", &config_.target_friendlies_);
			ImGui::Checkbox("Use Custom Ping", &config_.use_custom_ping_);
			if (config_.use_custom_ping_)
			{
				ImGui::SliderFloat("Custom ping (ms)", &config_.custom_ping_, 0.0f, 500.0f);
			}
			ImGui::Checkbox("Only show on line of sight", &config_.only_show_on_los_);

			ImGui::Separator();
			ImGui::Text("Aim assist visual settings:");
			ImGui::ColorEdit4("Aim assist colour", (float *)&visual_settings.aim_assist_colour_);
			ImGui::SliderFloat("Aim assist circle radius", &visual_settings.aim_assist_circle_radius_, 1.0f, 20.0f);
			ImGui::EndTabItem();
		}
	}
}