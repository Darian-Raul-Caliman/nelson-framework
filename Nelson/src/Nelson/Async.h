#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <type_traits>

namespace Nelson {

	struct TaskState
	{
		std::atomic<float> Progress{ 0.0f };
		std::atomic<bool>  Cancelled{ false };
		std::atomic<bool>  Finished{ false };
	};


	class TaskContext
	{
	public:
		explicit TaskContext(TaskState& state) : m_State(state) {}

		void SetProgress(float progress) { m_State.Progress = progress; }   
		bool IsCancelled() const { return m_State.Cancelled; }

	private:
		TaskState& m_State;
	};
	class Task
	{
	public:
		Task() = default;
		explicit Task(std::shared_ptr<TaskState> state) : m_State(std::move(state)) {}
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

	class Async
	{
	public:

		template<typename Work, typename Done>
		[[nodiscard]] static Task Run(Work work, Done onDone)
		{
			auto state = std::make_shared<TaskState>();

			Submit([state, work = std::move(work), onDone = std::move(onDone)]() mutable
				{
					TaskContext context(*state);

					if constexpr (std::is_invocable_v<Work&, TaskContext&>)
						Execute(state, [&] { return work(context); }, onDone);
					else
						Execute(state, [&] { return work(); }, onDone);
				});

			return Task(state);
		}

		template<typename Work>
		[[nodiscard]] static Task Run(Work work)
		{
			return Run(std::move(work), [](auto&&...) {});
		}

		static void RunOnMainThread(std::function<void()> fn);


		static void Init(std::function<void()> wakeMainThread, unsigned threadCount = 0);
		static void Shutdown();
		static void ProcessMainThreadQueue();
		static bool HasMainThreadWork();
		static bool HasRunningTasks() { return s_Running > 0; }

	private:
		static void Submit(std::function<void()> job);

		template<typename Call, typename Done>
		static void Execute(const std::shared_ptr<TaskState>& state, Call&& call, Done& onDone)
		{
			if (state->Cancelled)  
				return;

			using Result = decltype(call());
			try
			{
				if constexpr (std::is_void_v<Result>)
				{
					call();
					Finish(state, [onDone]() mutable { onDone(); });
				}
				else
				{
					
					auto result = std::make_shared<Result>(call());
					Finish(state, [onDone, result]() mutable { onDone(std::move(*result)); });
				}
			}
			catch (const std::exception& e)
			{
				ReportError(e.what());
				state->Finished = true;
			}
		}

		template<typename Deliver>
		static void Finish(const std::shared_ptr<TaskState>& state, Deliver deliver)
		{
			state->Progress = 1.0f;
			RunOnMainThread([state, deliver]() mutable
				{
					state->Finished = true;
					if (!state->Cancelled) 
						deliver();
				});
		}

		static void ReportError(const char* message);

		static std::atomic<int> s_Running;
	};
}