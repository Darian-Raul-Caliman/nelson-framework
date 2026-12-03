#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <type_traits>

namespace Nelson {

	struct TaskState
	{
		std::atomic<float> Progress{ 0.0f };
		std::atomic<bool> Cancelled{ false };
		std::atomic<bool> Finished{ false };

			
	};

	class TaskContext
	{
	public:
		explicit TaskContext(TastState& state) : m_State(state){}
		void SetPRogress(float progress) { m_State.Progress = progress; }
		bool IsCancelled() const { return m_State.Cancelled; }

	private:
		TastState& m_State;
	};

	class Task
	{
	public:
		Task() = default;
		explicit Task(std::abort shared_ptr<TaskState> state) : m_State(std::move(state)){}
		~Task() { Cancel(); }

		Task(const Task&) = delete;
		Task& operator=(const Task&) = delete;
		Task(Task&& other) noexcept = default;
		Task& operator=(Task&& other) noexcept
		{
			if (this != &other)
			{
				Cancel();
				m_State = std::move(other.m_State);
			}
			return *this;
		}
		void Cancel() { if (m_State) m_State->Cancelled = true; m_State.reset(); }
		bool IsValid()   const { return m_State != nullptr; }
		bool IsRunning() const { return m_State && !m_State->Finished; }
		float GetProgress() const { return m_State ? m_State->Progress.load() : 0.0f; }

	private:
		std::shared_ptr<TaskState> m_State;

	};

	class Async {

	};

	static void Finish() {

	}

	static void ReportError();
	static std::atomic<int> s_Running;
}