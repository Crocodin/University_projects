# pragma once

#include <condition_variable>
#include <functional>
#include <iostream>
#include <queue>
#include <vector>
#include <thread>

namespace HC {
	using std::vector, std::cout;

#define NUMBER_OF_THREADS 2

	class ThreadManager;

	class HamiltonianCycle {
		friend ThreadManager;
	private:
		int **adj;
		int n;
		int threadChildren;
		vector<int> path;
		ThreadManager *threadManager;
	public:

		explicit HamiltonianCycle(int** adj, const int n)
			: adj(adj), n(n), threadChildren(0), threadManager(nullptr) {}

		HamiltonianCycle(int** adj, const int n, const int threads, ThreadManager *threadManager)
			: adj(adj), n(n), threadChildren(threads), threadManager(threadManager) {}

		HamiltonianCycle(const HamiltonianCycle& hc)
			: adj(hc.adj), n(hc.n), threadChildren(hc.threadChildren), threadManager(hc.threadManager), path(hc.path) {}

		/// classic backtracking solution for finding a HamiltonianCycle
		/// sets the path to HamiltonianCycle::path
		/// return: true	-> if a cycle is found
		///			false	-> if no cycle is found
		bool sequentialApproach();

		/// for a path it continues from a set vertex and tries to finish the path
		/// if it backtracks to the starting vertex it is killed
		/// return: true	-> if a cycle is found
		///			false	-> if no cycle is found
		static bool __parallelApproach(HamiltonianCycle* hc);

		/// THIS FUNCTION IS A WRAPPER FOR static bool __parallelApproach(HamiltonianCycle* hc);
		/// it starts the execution of the parallel approach by adding itself to the ThreadManager queue
		static void parallelApproach(HamiltonianCycle* hc, ThreadManager *threadManager);


		void printPath() const;

		~HamiltonianCycle() = default;
	};

	class ThreadManager {
		friend HamiltonianCycle;
	private:
		// this is a counter that has the threads that we can recycle

		// workers
		std::vector<std::jthread> threads;

		// tasks
		std::queue<std::function<void()>> jobQueue;

		// the worker that found a hamiltonian cycle

		std::mutex stopMutex;
		std::condition_variable condition;
		std::atomic<int> threadsToUse;
		void ThreadLoop();
	public:
		std::atomic_bool stop{false};
		HamiltonianCycle* hc;
		explicit ThreadManager();

		/// terminated all the threads
		void Stop(HamiltonianCycle* answer);

		/// takes an HamiltonianCycle::parallelApproach and keep track of it
		void QueueWorker(const std::function<void()>& job);
		void Wait() const;
		~ThreadManager();
	};
};
