#pragma once

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#include "d3d12.h"
#include "dxgi1_4.h"

#include <string>
#include <functional>

bool HookDirectX(std::string window_name, std::function<void(void)> pre_render_callback = nullptr, std::function<void(void)> post_render_callback = nullptr);
