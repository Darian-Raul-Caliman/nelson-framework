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

	};

	class Async {

	};

	static void Finish() {

	}

	static void ReportError();
	static std::atomic<int> s_Running;
}