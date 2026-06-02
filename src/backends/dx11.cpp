#include <Game-Hacking-Framework/backends/dx11.hpp>
#include <Detours.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <Game-Hacking-Framework/game_hacking_framework.hpp>

std::function<void(void)> g_pre_render_callback{};
std::function<void(void)> g_post_render_callback{};

ID3D11Device *g_main_device{};
ID3D11DeviceContext *g_main_device_context{};
IDXGISwapChain *g_main_swapchain{};

HWND g_hwnd{};

using IDXGISwapChainPresentPrototype = HRESULT(__stdcall *)(IDXGISwapChain *, UINT, UINT);
IDXGISwapChainPresentPrototype original_swapchain_present{reinterpret_cast<IDXGISwapChainPresentPrototype>(0)};
HRESULT __stdcall IDXGISwapChainPresentHook(IDXGISwapChain *Swapchain, UINT SyncInterval, UINT Flags);

bool HookDirectX(std::string window_name, std::function<void(void)> pre_render_callback, std::function<void(void)> post_render_callback)
{
	g_hwnd = FindWindowA(NULL, window_name.c_str());
	if (!g_hwnd)
	{
		return false;
	}

	DXGI_SWAP_CHAIN_DESC sd{};
	ZeroMemory(&sd, sizeof(sd));
	sd.BufferCount = 1;
	sd.BufferDesc.Width = 640;
	sd.BufferDesc.Height = 480;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = g_hwnd;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.Windowed = TRUE;

	D3D_FEATURE_LEVEL feature_levels_requested{D3D_FEATURE_LEVEL_11_0};
	UINT num_levels_requested{1};
	D3D_FEATURE_LEVEL feature_levels_supported{};

	HRESULT hr{};
	if (FAILED(hr = D3D11CreateDeviceAndSwapChain(NULL,
												  D3D_DRIVER_TYPE_HARDWARE,
												  NULL,
												  0,
												  &feature_levels_requested,
												  num_levels_requested,
												  D3D11_SDK_VERSION, &sd,
												  &g_main_swapchain,
												  &g_main_device,
												  &feature_levels_supported,
												  &g_main_device_context)))
	{
		return false;
	}

	auto swapchain_vmt{*reinterpret_cast<size_t **>(g_main_swapchain)};
	auto present_first_instruction_address = *(swapchain_vmt + 8);
	original_swapchain_present = reinterpret_cast<IDXGISwapChainPresentPrototype>(present_first_instruction_address);

	DetourTransactionBegin();
	DetourUpdateThread(GetCurrentThread());
	DetourAttach(&(PVOID &)original_swapchain_present, IDXGISwapChainPresentHook);
	DetourTransactionCommit();

	g_main_device->Release();
	g_main_device_context->Release();
	g_main_swapchain->Release();

	g_pre_render_callback = pre_render_callback;
	g_post_render_callback = post_render_callback;

	return true;
}

HRESULT __stdcall IDXGISwapChainPresentHook(IDXGISwapChain *Swapchain, UINT SyncInterval, UINT Flags)
{
	static auto imgui_initialised{false};
	static ID3D11RenderTargetView *main_render_view_target_view{};

	if (!imgui_initialised)
	{
		g_main_swapchain = Swapchain;
		g_main_swapchain->GetDevice(__uuidof(g_main_device), (void **)&g_main_device);
		g_main_device->GetImmediateContext(&g_main_device_context);

		DXGI_SWAP_CHAIN_DESC sd{};
		g_main_swapchain->GetDesc(&sd);

		ImGui::CreateContext();
		ImGuiIO &io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.IniFilename = nullptr;

		ImGui_ImplWin32_Init(g_hwnd);
		ImGui_ImplDX11_Init(g_main_device, g_main_device_context);

		ID3D11Texture2D *back_buffer{};

		g_main_swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID *)&back_buffer);
		g_main_device->CreateRenderTargetView(back_buffer, NULL, &main_render_view_target_view);
		back_buffer->Release();

		ImGuiStyle &style = ImGui::GetStyle();
		style.WindowBorderSize = 0.0f;

		imgui_initialised = true;
	}

	if (imgui_initialised)
	{
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();

		ImGui::NewFrame();

		if (g_pre_render_callback)
		{
			g_pre_render_callback();
		}

		game_hacking_framework::Draw();

		if (g_post_render_callback)
		{
			g_post_render_callback();
		}

		ImGui::EndFrame();
		ImGui::Render();

		g_main_device_context->OMSetRenderTargets(1, &main_render_view_target_view, NULL);
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	}

	return original_swapchain_present(Swapchain, SyncInterval, Flags);
}