
#include "nspch.h"
#include "Async.h"

#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#ifdef NELSON_ASYNC_STANDALONE_TEST
#include "Nelson/Log.h"
#endif

namespace Nelson {
	static std::vector<std::thread> s_Workers;
	static std::queue<std::function<void()>> s_Jobs;
	static std::mutex s_JobsMutex;
	static std::condition_variable s_JobsAvailable;
	static bool s_Stopping = false;

	static std::vector<std::function<void()>> s_MainQueue;
	static std::mutex s_MainMutex;
	static std::function<void()> s_WakeMainThread;

	std::atomic<int> Async::s_Running{ 0 };

	static void WorkerLoop() {

		while (true)
		{
			std::function<void()> job; {
				std::unique_lock<std::mutex> lock(s_JobsMutex);

				s_JobsAvailable.wait(lock, [] {return s_Stopping || !s_Jobs.empty();});
				if (s_Stopping)
					return;
				job = std::move(s_Jobs.front());
				s_Jobs.pop();
			}
			job();
		}

	}

	void Async::Init(std::function<void()> wakeMainThread, unsigned threadCount) {

	}

	void Async::Shutdown() {

	}

	void Async::Shutdown() {

	}

	void Async::RunOnMainThread() {

	}

	void Async::ProcessMainThreadQueue() {

	}

	bool Async::HasMainThreadWork() {

	}

	void Async::ReportError() {

	}
}