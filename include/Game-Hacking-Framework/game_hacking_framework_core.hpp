#pragma once

#include <mutex>

namespace game_hacking_framework
{
	template <typename T>
	class Singleton
	{
	public:
		static T &GetInstance()
		{
			static T instance;
			return instance;
		}

		Singleton(const Singleton &) = delete;
		Singleton &operator=(const Singleton &) = delete;
		Singleton(Singleton &&) = delete;
		Singleton &operator=(Singleton &&) = delete;

	protected:
		Singleton() = default;
		~Singleton() = default;
	};

	// Base inteface class for anything that needs to be ticked and drawn, such as aimbot, ESP etc.
	class ITickableAndDrawable
	{
	public:
		virtual void Tick(void) = 0;
		virtual void Draw(void) = 0;
		virtual void DrawMenu(void) = 0;
		virtual ~ITickableAndDrawable() {};
	};

	// CRTP base class for tickable and drawable objects
	template <typename T>
	class TickableAndDrawableBase : public ITickableAndDrawable, public Singleton<T>
	{
	protected:
		TickableAndDrawableBase() = default;

	public:
		// Mutex for synchronizing access to data and tick/draw calls
		std::recursive_mutex mutex_{};

	public:
		void Tick(void) final
		{
			std::lock_guard<std::recursive_mutex> lock(mutex_);
			auto casted{static_cast<T *>(this)};
			// Always reset draw data at the start of tick
			casted->data_ = typename T::Data{};
			// Perform tick logic
			casted->TickImpl();
			// Invalidate tick data after tick logic is done to ensure draw logic doesn't use stale tick data
			casted->tick_data_ = typename T::TickData{};
		}

		void Draw(void) final
		{
			std::lock_guard<std::recursive_mutex> lock(mutex_);
			auto casted{static_cast<T *>(this)};
			// Perform draw logic
			casted->DrawImpl();
			// Invalidate draw data after draw logic is done to ensure tick logic doesn't use stale draw data
			casted->data_ = typename T::Data{};
		}

		void DrawMenu(void) final
		{
			std::lock_guard<std::recursive_mutex> lock(mutex_);
			auto casted{static_cast<T *>(this)};
			// Perform menu draw logic
			casted->DrawMenuImpl();
		}
	};
}