#include "nspch.h"
#include "Async.h"

#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#ifndef NELSON_ASYNC_STANDALONE_TEST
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

	static void WorkerLoop()
	{
		while (true)
		{
			std::function<void()> job;
			{
				std::unique_lock<std::mutex> lock(s_JobsMutex);
				s_JobsAvailable.wait(lock, [] { return s_Stopping || !s_Jobs.empty(); });
				if (s_Stopping)
					return;
				job = std::move(s_Jobs.front());
				s_Jobs.pop();
			}
		
			job();
		}
	}

	void Async::Init(std::function<void()> wakeMainThread, unsigned threadCount)
	{
		s_WakeMainThread = std::move(wakeMainThread);
		s_Stopping = false;

		if (threadCount == 0)
		{
			unsigned hw = std::thread::hardware_concurrency();
			threadCount = hw > 1 ? hw - 1 : 1;  
		}

		for (unsigned i = 0; i < threadCount; i++)
			s_Workers.emplace_back(WorkerLoop);
	}

	void Async::Shutdown()
	{
		{
			std::lock_guard<std::mutex> lock(s_JobsMutex);
			s_Stopping = true;
			std::queue<std::function<void()>>().swap(s_Jobs);   
		}
		s_JobsAvailable.notify_all();

		for (std::thread& worker : s_Workers)
			if (worker.joinable())
				worker.join();
		s_Workers.clear();

		std::lock_guard<std::mutex> lock(s_MainMutex);
		s_MainQueue.clear();  
		s_Running = 0;
	}

	void Async::Submit(std::function<void()> job)
	{
		s_Running++;
		{
			std::lock_guard<std::mutex> lock(s_JobsMutex);
			s_Jobs.push([job = std::move(job)] { job(); s_Running--; });
		}
		s_JobsAvailable.notify_one();   
	}

	void Async::RunOnMainThread(std::function<void()> fn)
	{
		{
			std::lock_guard<std::mutex> lock(s_MainMutex);
			s_MainQueue.push_back(std::move(fn));
		}

		if (s_WakeMainThread)
			s_WakeMainThread();
	}

	void Async::ProcessMainThreadQueue()
	{
		std::vector<std::function<void()>> queue;
		{
			std::lock_guard<std::mutex> lock(s_MainMutex);
			queue.swap(s_MainQueue);
		}

		for (auto& fn : queue)
			fn();
	}

	bool Async::HasMainThreadWork()
	{
		std::lock_guard<std::mutex> lock(s_MainMutex);
		return !s_MainQueue.empty();
	}

	void Async::ReportError(const char* message)
	{
#ifndef NELSON_ASYNC_STANDALONE_TEST
		NS_CORE_ERROR("Async task failed: {0}", message);
#else
		std::fprintf(stderr, "Async task failed: %s\n", message);
#endif
	}
}