#include <Game-Hacking-Framework/backends/dx12.hpp>
#include <Detours.h>

#include <imgui.h>
#include <imgui_impl_dx12.h>
#include <imgui_impl_win32.h>

#include <Game-Hacking-Framework/game_hacking_framework.hpp>

using IDXGISwapChainPresentPrototype = HRESULT(__stdcall *)(IDXGISwapChain *, UINT, UINT);
using ExecuteCommandListsPrototype = void(__stdcall *)(ID3D12CommandQueue *, UINT, ID3D12CommandList *const *);

HRESULT __stdcall IDXGISwapChainPresentHook(IDXGISwapChain *Swapchain, UINT SyncInterval, UINT Flags);
void __stdcall ExecuteCommandListsHook(ID3D12CommandQueue *Queue, UINT NumCommandLists, ID3D12CommandList *const *ppCommandLists);

static constexpr UINT kFrameCount{3};

struct FrameContext
{
	ID3D12CommandAllocator *command_allocator{};
	D3D12_CPU_DESCRIPTOR_HANDLE render_target_descriptor{};
	ID3D12Fence *fence{};
	UINT64 fence_value{};
	HANDLE fence_event{};
};

std::function<void(void)> g_pre_render_callback{};
std::function<void(void)> g_post_render_callback{};

static constexpr UINT kSrvHeapSize{64};

ID3D12Device *g_main_device{};
ID3D12CommandQueue *g_main_command_queue{};
ID3D12DescriptorHeap *g_rtv_heap{};
ID3D12DescriptorHeap *g_srv_heap{};
UINT g_srv_heap_alloc_index{};
ID3D12GraphicsCommandList *g_command_list{};
ID3D12Resource *g_render_targets[kFrameCount]{};
FrameContext g_frames[kFrameCount]{};

HWND g_hwnd{};

using IDXGISwapChainPresentPrototype = HRESULT(__stdcall *)(IDXGISwapChain *, UINT, UINT);
using ExecuteCommandListsPrototype = void(__stdcall *)(ID3D12CommandQueue *, UINT, ID3D12CommandList *const *);

IDXGISwapChainPresentPrototype original_swapchain_present{reinterpret_cast<IDXGISwapChainPresentPrototype>(0)};
ExecuteCommandListsPrototype original_execute_command_lists{reinterpret_cast<ExecuteCommandListsPrototype>(0)};

HRESULT __stdcall IDXGISwapChainPresentHook(IDXGISwapChain *Swapchain, UINT SyncInterval, UINT Flags);
void __stdcall ExecuteCommandListsHook(ID3D12CommandQueue *Queue, UINT NumCommandLists, ID3D12CommandList *const *ppCommandLists);

bool HookDirectX(std::string window_name, std::function<void(void)> pre_render_callback, std::function<void(void)> post_render_callback)
{
	g_hwnd = FindWindowA(NULL, window_name.c_str());
	if (!g_hwnd)
	{
		return false;
	}

	ID3D12Device *dummy_device{};
	if (FAILED(D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dummy_device))))
	{
		return false;
	}

	D3D12_COMMAND_QUEUE_DESC queue_desc{};
	queue_desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	queue_desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

	ID3D12CommandQueue *dummy_command_queue{};
	if (FAILED(dummy_device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&dummy_command_queue))))
	{
		dummy_device->Release();
		return false;
	}

	WNDCLASSEX wc{};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = DefWindowProc;
	wc.hInstance = GetModuleHandle(nullptr);
	wc.lpszClassName = TEXT("DX12DummyWindow");
	RegisterClassEx(&wc);
	HWND dummy_hwnd = CreateWindowEx(0, wc.lpszClassName, TEXT(""), WS_OVERLAPPED, 0, 0, 1, 1, NULL, NULL, wc.hInstance, NULL);

	IDXGIFactory4 *factory{};
	if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
	{
		DestroyWindow(dummy_hwnd);
		UnregisterClass(wc.lpszClassName, wc.hInstance);
		dummy_command_queue->Release();
		dummy_device->Release();
		return false;
	}

	DXGI_SWAP_CHAIN_DESC1 sd{};
	sd.BufferCount = kFrameCount;
	sd.Width = 1;
	sd.Height = 1;
	sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	IDXGISwapChain1 *dummy_swapchain{};
	if (FAILED(factory->CreateSwapChainForHwnd(dummy_command_queue, dummy_hwnd, &sd, nullptr, nullptr, &dummy_swapchain)))
	{
		factory->Release();
		DestroyWindow(dummy_hwnd);
		UnregisterClass(wc.lpszClassName, wc.hInstance);
		dummy_command_queue->Release();
		dummy_device->Release();
		return false;
	}

	// Hook Present (VMT index 8) and ExecuteCommandLists (VMT index 10)
	auto swapchain_vmt{*reinterpret_cast<size_t **>(dummy_swapchain)};
	original_swapchain_present = reinterpret_cast<IDXGISwapChainPresentPrototype>(*(swapchain_vmt + 8));

	auto queue_vmt{*reinterpret_cast<size_t **>(dummy_command_queue)};
	original_execute_command_lists = reinterpret_cast<ExecuteCommandListsPrototype>(*(queue_vmt + 10));

	DetourTransactionBegin();
	DetourUpdateThread(GetCurrentThread());
	DetourAttach(&(PVOID &)original_swapchain_present, IDXGISwapChainPresentHook);
	DetourAttach(&(PVOID &)original_execute_command_lists, ExecuteCommandListsHook);
	DetourTransactionCommit();

	dummy_swapchain->Release();
	factory->Release();
	dummy_command_queue->Release();
	dummy_device->Release();
	DestroyWindow(dummy_hwnd);
	UnregisterClass(wc.lpszClassName, wc.hInstance);

	g_pre_render_callback = pre_render_callback;
	g_post_render_callback = post_render_callback;

	return true;
}

void __stdcall ExecuteCommandListsHook(ID3D12CommandQueue *Queue, UINT NumCommandLists, ID3D12CommandList *const *ppCommandLists)
{
	if (!g_main_command_queue)
	{
		g_main_command_queue = Queue;
	}

	original_execute_command_lists(Queue, NumCommandLists, ppCommandLists);
}

HRESULT __stdcall IDXGISwapChainPresentHook(IDXGISwapChain *Swapchain, UINT SyncInterval, UINT Flags)
{
	static auto imgui_initialised{false};

	if (!imgui_initialised && g_main_command_queue)
	{
		IDXGISwapChain3 *swapchain3{};
		Swapchain->QueryInterface(IID_PPV_ARGS(&swapchain3));
		swapchain3->GetDevice(IID_PPV_ARGS(&g_main_device));

		DXGI_SWAP_CHAIN_DESC1 sc_desc{};
		swapchain3->GetDesc1(&sc_desc);

		D3D12_DESCRIPTOR_HEAP_DESC rtv_heap_desc{};
		rtv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		rtv_heap_desc.NumDescriptors = kFrameCount;
		rtv_heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		g_main_device->CreateDescriptorHeap(&rtv_heap_desc, IID_PPV_ARGS(&g_rtv_heap));

		D3D12_DESCRIPTOR_HEAP_DESC srv_heap_desc{};
		srv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		srv_heap_desc.NumDescriptors = kSrvHeapSize;
		srv_heap_desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		g_main_device->CreateDescriptorHeap(&srv_heap_desc, IID_PPV_ARGS(&g_srv_heap));
		g_srv_heap_alloc_index = 0;

		auto rtv_step{g_main_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV)};
		for (UINT i{0}; i < kFrameCount; ++i)
		{
			g_main_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_frames[i].command_allocator));
			swapchain3->GetBuffer(i, IID_PPV_ARGS(&g_render_targets[i]));

			g_frames[i].render_target_descriptor = g_rtv_heap->GetCPUDescriptorHandleForHeapStart();
			g_frames[i].render_target_descriptor.ptr += static_cast<SIZE_T>(i) * rtv_step;
			g_main_device->CreateRenderTargetView(g_render_targets[i], NULL, g_frames[i].render_target_descriptor);

			g_main_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_frames[i].fence));
			g_frames[i].fence_value = 0;
			g_frames[i].fence_event = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		}

		g_main_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_frames[0].command_allocator, NULL, IID_PPV_ARGS(&g_command_list));
		g_command_list->Close();

		ImGui::CreateContext();
		ImGuiIO &io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.IniFilename = nullptr;

		ImGui_ImplWin32_Init(g_hwnd);
		ImGui_ImplDX12_InitInfo dx12_init_info{};
		dx12_init_info.Device = g_main_device;
		dx12_init_info.CommandQueue = g_main_command_queue;
		dx12_init_info.NumFramesInFlight = kFrameCount;
		dx12_init_info.RTVFormat = sc_desc.Format;
		dx12_init_info.SrvDescriptorHeap = g_srv_heap;
		dx12_init_info.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo *info, D3D12_CPU_DESCRIPTOR_HANDLE *out_cpu, D3D12_GPU_DESCRIPTOR_HANDLE *out_gpu)
		{
			UINT step = info->Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
			UINT index = g_srv_heap_alloc_index++;
			out_cpu->ptr = info->SrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart().ptr + static_cast<SIZE_T>(index) * step;
			out_gpu->ptr = info->SrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart().ptr + static_cast<SIZE_T>(index) * step;
		};
		dx12_init_info.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo *, D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE) {};
		ImGui_ImplDX12_Init(&dx12_init_info);
		ImGuiStyle &style = ImGui::GetStyle();
		style.WindowBorderSize = 0.0f;

		swapchain3->Release();
		imgui_initialised = true;
	}

	if (imgui_initialised)
	{
		IDXGISwapChain3 *swapchain3{};
		Swapchain->QueryInterface(IID_PPV_ARGS(&swapchain3));
		auto frame_index{swapchain3->GetCurrentBackBufferIndex()};
		swapchain3->Release();

		auto &frame{g_frames[frame_index]};
		if (frame.fence_value > 0 && frame.fence->GetCompletedValue() < frame.fence_value)
		{
			frame.fence->SetEventOnCompletion(frame.fence_value, frame.fence_event);
			WaitForSingleObject(frame.fence_event, INFINITE);
		}
		frame.command_allocator->Reset();
		g_command_list->Reset(frame.command_allocator, NULL);

		D3D12_RESOURCE_BARRIER barrier{};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
		barrier.Transition.pResource = g_render_targets[frame_index];
		barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
		barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
		g_command_list->ResourceBarrier(1, &barrier);

		g_command_list->OMSetRenderTargets(1, &frame.render_target_descriptor, FALSE, NULL);
		g_command_list->SetDescriptorHeaps(1, &g_srv_heap);

		ImGui_ImplDX12_NewFrame();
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
		ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), g_command_list);

		barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
		barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
		g_command_list->ResourceBarrier(1, &barrier);
		g_command_list->Close();

		g_main_command_queue->ExecuteCommandLists(1, reinterpret_cast<ID3D12CommandList *const *>(&g_command_list));
		++frame.fence_value;
		g_main_command_queue->Signal(frame.fence, frame.fence_value);
	}

	return original_swapchain_present(Swapchain, SyncInterval, Flags);
}
