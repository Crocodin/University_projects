## Parallelizing techniques

Given a directed graph, find a Hamiltonean cycle, if one exists. Use a specified number of threads to parallelize the search. Important The search should start from a fixed vertex (no need to take each vertex as the starting point), however, the splitting of the work between threads should happen at several levels, for all possible choices among the neighbors of each current vertex.

For example, if you have 8 threads and the first vertex has an out-degree of 3, two of the branches will have 3 threads allocated each, and the remaining branch will have 2 threads. Then, if on the first branch the neighbor of the start vertex has a 4 out-neighbors distinct from the start vertex, then two of them will be explored by one thread, and the last thread will explore the other 2 neighbors; further down, there will be non-parallel search.

### Solution

For the sequential version is the classic solution: backtracking. For the parallel solution I used a `Thread Manager` that combined with the `HamiltonianCycle` class would act as some sort of forked thread pool and this execution would be called recursively.
```c++
bool HC::HamiltonianCycle::__parallelApproach(HamiltonianCycle* hc) {
	/// [...] starting conditions to see if we found a cycle or one was found by a diffren thread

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

                /// this the "classic" backtracking
				if (HamiltonianCycle::__parallelApproach(hc))
					return true;	// it returns true only if the first check return true, so we don't need to stop the ThreadManager

				hc->path.pop_back();
			} else {
				/// [...] init of variables
				const int plus = globalThreadManager->threadsToUse.exchange(0);
				// this one will get the threads from the parent but also any leftover threads from manager
				newHC->threadChildren = newThreadChildren + plus;
				newHC->path.push_back(elem);
				hc->threadChildren -= newThreadChildren;

				globalThreadManager->QueueWorker([&newHC, elem] {
					/// [...] adding the new thread in the ThreadManager
				});
				numberOfSAfePaths--;
			}
		}
	return false;
}
```

### Results
![img.png](img.png)

![plot.png](plot.png)