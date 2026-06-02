
#include <imgui.h>

#include <Game-Hacking-Framework/game_hacking_framework.hpp>
#include <Game-Hacking-Framework/player.hpp>
#include <Game-Hacking-Framework/aimbot.hpp>
#include <Game-Hacking-Framework/esp.hpp>
#include <Game-Hacking-Framework/hud.hpp>
#include <Game-Hacking-Framework/bridge.hpp>
#include <Game-Hacking-Framework/globals.hpp>
#include <Game-Hacking-Framework/helper.hpp>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
WNDPROC g_original_wndproc_handler{};

namespace game_hacking_framework
{
	LRESULT WINAPI HookedWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		{
			auto &globals{Globals::GetInstance()};
			std::lock_guard<std::recursive_mutex> lock(globals.mutex_);
			// Toggle menu with INSERT key
			if (msg == WM_KEYDOWN && wParam == VK_INSERT)
			{
				globals.menu_open_ = !globals.menu_open_;
			}

			if (msg == WM_KEYDOWN)
			{
				if (wParam == VK_LCONTROL || wParam == VK_CONTROL)
				{
					Aimbot::GetInstance().EnableAutoAim();
				}
			}
			else if (msg == WM_KEYUP)
			{
				if (wParam == VK_LCONTROL || wParam == VK_CONTROL)
				{
					Aimbot::GetInstance().DisableAutoAim();
				}
			}

			CustomWndProcHandler(hWnd, msg, wParam, lParam);

			// Let ImGui handle input when menu is visible
			if (globals.menu_open_)
			{
				ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
			}
		}
		return CallWindowProcW(reinterpret_cast<WNDPROC>(g_original_wndproc_handler), hWnd, msg, wParam, lParam);
	}

	bool Setup(std::string window_name)
	{
		auto &globals{Globals::GetInstance()};
		std::lock_guard<std::recursive_mutex> lock(globals.mutex_);

		auto hwnd{FindWindowA(nullptr, window_name.c_str())};
		if (hwnd)
		{
			g_original_wndproc_handler = reinterpret_cast<WNDPROC>(SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(HookedWndProc)));

			SetupConfigurations();
			SetupCustomTickableAndDrawables();
			return true;
		}
		return false;
	}

	void Tick(void)
	{
		auto &globals{Globals::GetInstance()};
		std::lock_guard<std::recursive_mutex> lock(globals.mutex_);

		Aimbot::GetInstance().Tick();
		ESP::GetInstance().Tick();
		HUD::GetInstance().Tick();

		for (auto &tickable_and_drawable : globals.custom_tickable_and_drawables)
		{
			tickable_and_drawable->Tick();
		}

		// Immediately invalidate data once everything has ticked
		globals.Invalidate();

		globals.ticked_but_not_drawn_ = true;
	}

	void Draw(void)
	{
		auto &globals{Globals::GetInstance()};
		std::lock_guard<std::recursive_mutex> lock(globals.mutex_);
		auto screen_size{ImGui::GetIO().DisplaySize};
		auto screen_size_vector2d = Vector2D(screen_size.x, screen_size.y);

		globals.screen_size_ = screen_size_vector2d;
		globals.screen_center_ = screen_size_vector2d / 2;

		Aimbot::GetInstance().Draw();
		ESP::GetInstance().Draw();
		HUD::GetInstance().Draw();

		for (auto &tickable_and_drawable : globals.custom_tickable_and_drawables)
		{
			tickable_and_drawable->Draw();
		}

		if (globals.menu_open_)
		{
			ImGui::Begin("Game Hacking Framework");

			if (ImGui::BeginTabBar("##Tabs"))
			{
				Aimbot::GetInstance().DrawMenu();
				ESP::GetInstance().DrawMenu();
				HUD::GetInstance().DrawMenu();

				for (auto &tickable_and_drawable : globals.custom_tickable_and_drawables)
				{
					tickable_and_drawable->DrawMenu();
				}

				ImGui::EndTabBar();
			}

			ImGui::End();
		}

		globals.ticked_but_not_drawn_ = false;
	}
}