#ifndef THREADPOOL_HPP
#define THREADPOOL_HPP

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>

class ThreadPool {
public:
	void Start();
	void Stop();
	void QueueJob(const std::function<void()>& job);
	bool IsBusy();
private:
	void ThreadLoop();

	bool should_terminate = false;
	std::mutex queue_mutex;
	std::condition_variable condition;
	std::vector<std::thread> threads;
	std::queue<std::function<void()>> jobs;
};

#endif //THREADPOOL_HPP
