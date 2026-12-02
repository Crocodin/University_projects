#include "ThreadPool.hpp"

void ThreadPool::Start() {
	const u_int32_t numThreads = std::thread::hardware_concurrency();
	printf("numThreads: %u\n", numThreads); // for debugging & report
	for (u_int32_t i = 0; i < numThreads; i++) {
		this->threads.emplace_back(&ThreadPool::ThreadLoop, this);
	}
}

void ThreadPool::ThreadLoop() {
	while (true) {
		std::function<void()> job;
		{
			std::unique_lock<std::mutex> lock(this->queue_mutex);
			condition.wait(lock, [this] {
				return !jobs.empty() || this->should_terminate;
			});
			if (this->should_terminate)
				return;
			job = std::move(jobs.front());
			jobs.pop();
		}
		job();
	}
}

void ThreadPool::QueueJob(const std::function<void()> &job) {
	{
		std::unique_lock<std::mutex> lock(this->queue_mutex);
		this->jobs.emplace(job);
	}
	condition.notify_one();
}

bool ThreadPool::IsBusy() {
	std::unique_lock<std::mutex> lock(queue_mutex);
	return !jobs.empty();
}

void ThreadPool::Stop() {
	{
		std::unique_lock<std::mutex> lock(queue_mutex);
		should_terminate = true;
	}
	condition.notify_all();
	for (std::thread& thread : threads) {
		thread.join();
	}
	threads.clear();
}


