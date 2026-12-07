#include <iostream>
#include <vector>
#include <random>
#include "HamiltonianCycle.hpp"

using std::vector;

std::vector<std::vector<int>> makeRandomGraph(int n, double density, unsigned seed = 42) {
	std::vector<std::vector<int>> m(n, std::vector<int>(n, 0));
	std::mt19937 rng(seed);
	std::bernoulli_distribution edge(density);
	for (int i = 0; i < n; i++)
		for (int j = i + 1; j < n; j++)
			if (edge(rng))
				m[i][j] = m[j][i] = 1;   // undirected, symmetric
	return m;
}

struct Graph {
	std::vector<std::vector<int>> data;
	std::vector<int*> rows;
	int n;

	explicit Graph(std::vector<std::vector<int>> m)
		: data(std::move(m)), n(static_cast<int>(data.size())) {
		rows.reserve(n);
		for (auto& row : data) rows.push_back(row.data());
	}

	Graph(const Graph&) = delete;             // a copy would point into the other object's data
	Graph& operator=(const Graph&) = delete;

	int** adj() { return rows.data(); }
};

int main() {
	int n = 50;
	Graph g(makeRandomGraph(n, 0.3));

	auto* threadManager = new HC::ThreadManager();
	auto* hc = new HC::HamiltonianCycle(g.adj(), n, NUMBER_OF_THREADS, threadManager);

	auto start = std::chrono::high_resolution_clock::now();
	if (hc->sequentialApproach()) {
		hc->printPath();
	} else {
		std::cout << "No cycle found... :((" << std::endl;
	}
	auto stop = std::chrono::high_resolution_clock::now();
	auto duration = std::chrono::duration_cast<std::chrono::microseconds>(stop - start);
	std::cout << duration.count() << " microseconds" << std::endl;

	start = std::chrono::high_resolution_clock::now();
	HC::HamiltonianCycle::parallelApproach(hc, threadManager);
	if (threadManager->stop) {
		threadManager->hc->printPath();
	} else {
		std::cout << "No cycle found... :((" << std::endl;
	}
	stop = std::chrono::high_resolution_clock::now();
	duration = std::chrono::duration_cast<std::chrono::microseconds>(stop - start);
	std::cout << duration.count() << " microseconds" << std::endl;

	delete threadManager;
	return 0;
}