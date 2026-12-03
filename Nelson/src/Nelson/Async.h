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