#include "HamiltonianCycle.hpp"

#include <mutex>

using std::vector;

void HC::HamiltonianCycle::printPath() const {
	for (const auto elem : this->path) {
		std::cout << elem << " ";
	}
	std::cout << path[0] << '\n';
}

bool isSafe(const int vertex, int** const adj, const vector<int>& path) {
	if (!adj[path[path.size() - 1]][vertex])
		// is there an element between the last elem and the candidate?
		return false;

	for (const auto elem : path)
		if (elem == vertex)
			return false;

	return true;
}

bool recursiveHC(int **adj, vector<int> &path, int size) {
	const int currentVertex = path[path.size() - 1];

	if (const int currentIndex = path.size(); size == currentIndex)
		// is there an edge between the last and first element?
		return adj[path[currentIndex - 1]][path[0]];

	for (int elem = 0; elem < size; ++elem) {
		if (isSafe(elem, adj, path)) {
			path.push_back(elem);

			if (recursiveHC(adj, path, size))
				return true;

			path.pop_back();
		}
	}
	return false;
}

bool HC::HamiltonianCycle::sequentialApproach() {
	path.clear();
	path.push_back(0);	// the first node
	return recursiveHC(this->adj, path, this->n);
}

bool HC::HamiltonianCycle::__parallelApproach(HamiltonianCycle* hc) {
	if (hc->threadManager->stop) return false; // a solution was already found
	if (const int currentIndex = hc->path.size(); currentIndex == hc->n)
		if (hc->adj[hc->path[currentIndex - 1]][0]) {
			hc->threadManager->Stop(hc);
			return true;
		} else return false;

	int numberOfSAfePaths = 0;
	for (int elem = 0; elem < hc->n; ++elem)
		if (isSafe(elem, hc->adj, hc->path))
			numberOfSAfePaths++;
	
	if (numberOfSAfePaths == 0)
		return false;

	const int newThreadChildren = hc->threadChildren / numberOfSAfePaths;
	for (int elem = 0; elem < hc->n; ++elem)
		if (isSafe(elem, hc->adj, hc->path)) {
			if (newThreadChildren == 0 or numberOfSAfePaths == 1) {
				// we might find that some new threads are open, but no current thread will have more newThreadChildren != 0 because it's current children are 1 or lower than the path
				const int plus = hc->threadManager->threadsToUse.exchange(0);
				// if we can't split the children we just continue in a normal sequential-ish approach
				// until we can slip, or we found a deadend
				hc->path.push_back(elem);
				hc->threadChildren += plus;

				if (HamiltonianCycle::__parallelApproach(hc))
					return true;	// it returns true only if the first check return true, so we don't need to stop the ThreadManager

				hc->path.pop_back();
			} else {
				auto* globalThreadManager = hc->threadManager;
				auto newHC = new HamiltonianCycle(*hc);
				const int plus = globalThreadManager->threadsToUse.exchange(0);

				// this one will get the threads from the parent but also any leftover threads from manager
				newHC->threadChildren = newThreadChildren + plus;
				newHC->path.push_back(elem);
				hc->threadChildren -= newThreadChildren;

				globalThreadManager->QueueWorker([&newHC, elem] {
					if (HamiltonianCycle::__parallelApproach(newHC))
						newHC->threadManager->Stop(newHC);
					else {
						newHC->threadManager->threadsToUse.fetch_add(newHC->threadChildren); // the thread was killed so now we add it back in the pool
						delete newHC;
					}
				});
				numberOfSAfePaths--;
			}
		}
	return false;
}

void HC::HamiltonianCycle::parallelApproach(HamiltonianCycle *hc, ThreadManager *threadManager) {
	hc->path.clear();
	hc->path.push_back(0);
	threadManager->QueueWorker([&] {
		if (HamiltonianCycle::__parallelApproach(hc))
			hc->threadManager->Stop(hc);
		else {
			hc->threadManager->threadsToUse.fetch_add(hc->threadChildren); // the thread was killed so now we add it back in the pool
			delete hc;
		}
	});
	threadManager->Wait();
}


void HC::ThreadManager::Stop(HamiltonianCycle *answer) {
	{
		std::unique_lock<std::mutex> lock(this->stopMutex);
		if (!this->stop) {
			this->hc = answer;
			this->stop = true;
		}
	}
	condition.notify_all();
	for (auto& worker : this->threads) {
		worker.request_stop();
	}
}

void HC::ThreadManager::ThreadLoop() {
	while (true) {
		std::function<void()> job;
		{
			std::unique_lock<std::mutex> lock(this->stopMutex);
			condition.wait(lock, [this] {
				return !jobQueue.empty() || this->stop;
			});
			if (this->stop)
				return;
			job = std::move(jobQueue.front());
			jobQueue.pop();
		}
		job();
	}
}


void HC::ThreadManager::QueueWorker(const std::function<void()> &task) {
	{
		std::unique_lock<std::mutex> lock(this->stopMutex);
		this->jobQueue.emplace(task);
	}
	condition.notify_one();
}

HC::ThreadManager::ThreadManager()
	: threadsToUse(0), hc(nullptr) {
	for (int i = 0; i < NUMBER_OF_THREADS; i++) {
		this->threads.emplace_back([this] { ThreadLoop(); });
	}
}

void HC::ThreadManager::Wait() const {
	while (!this->stop && this->threadsToUse.load() < NUMBER_OF_THREADS) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

HC::ThreadManager::~ThreadManager() {
	{
		std::unique_lock<std::mutex> lock(stopMutex);
		stop = true;
	}
	condition.notify_all();          // wake idle workers
	for (auto& t : threads)          // join here, explicitly
		if (t.joinable()) t.join();

	delete this->hc;
}
