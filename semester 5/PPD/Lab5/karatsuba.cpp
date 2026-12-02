#include <fstream>
#include <iostream>
#include <bits/stdc++.h>

#include "ThreadPool.hpp"
using std::vector;

vector<int> padPolynomial(const vector<int>& poly, size_t targetSize) {
	vector<int> padded = poly;
	while (padded.size() < targetSize) {
		padded.push_back(0);
	}
	return padded;
}

void readPolynomials(const char* polynomialsFile, vector<long>& polynomials) {
	std::ifstream file(polynomialsFile);
	std::string line;
	if (!file) {
		std::cerr << "Error opening file " << polynomialsFile << std::endl;
		exit(1);
	}
	for (int number; file >> number; ) polynomials.push_back(number);
}

template <typename T>
void print_vector(const vector<T> & vector) {
	for (auto elem : vector) std::cout << elem << " ";
	std::cout<< std::endl;
}

struct Split { vector<long> low1, high1, low2, high2, sum1, sum2; };

Split makeSplit(const vector<long>& a, const vector<long>& b) {
	const size_t half = a.size() / 2;
	Split s;
	s.low1.assign(a.begin(), a.begin() + half);
	s.high1.assign(a.begin() + half, a.end());
	s.low2.assign(b.begin(), b.begin() + half);
	s.high2.assign(b.begin() + half, b.end());
	s.sum1.resize(half);
	s.sum2.resize(half);
	for (size_t i = 0; i < half; i++) {
		s.sum1[i] = s.low1[i] + s.high1[i];
		s.sum2[i] = s.low2[i] + s.high2[i];
	}
	return s;
}

vector<long> combine(const vector<long>& pLow, const vector<long>& pHigh, const vector<long>& pSum, size_t n) {
	const size_t half = n / 2;
	vector<long> result(2 * n - 1, 0);
	for (size_t i = 0; i < pLow.size(); i++) {
		result[i] += pLow[i];								// r0
		result[i + half] += pSum[i] - pLow[i] - pHigh[i];	// middle = r1 - r0 - r2
		result[i + 2 * half] += pHigh[i];					// r2
	}
	return result;
}

vector<long> karatsuba(const vector<long>& a, const vector<long>& b) {
	const size_t n = a.size();
	if (n == 1) return {a[0] * b[0]};

	const size_t half = n / 2;
	Split s = makeSplit(a, b);

	vector<long> pLow  = karatsuba(s.low1, s.low2);		// r0
	vector<long> pHigh = karatsuba(s.high1, s.high2);	// r2
	vector<long> pSum  = karatsuba(s.sum1, s.sum2);		// r1

	return combine(pLow, pHigh, pSum, n);
}

constexpr int CUTOFF = 16;

struct Task {
	vector<long> a, b;
	vector<long> result;
	vector<long> part[3];                   // r0, r1, r2
	Task* parent = nullptr;
	int slot = 0;                           // which child of the parent I am
	std::atomic<int> pending{3};          // children not finished yet
	std::unique_ptr<Task> kids[3];
};

void finish(Task* t, std::latch& done) {
	// this is the main body of the normal karatsuba
	while (t->parent != nullptr) {
		Task* p = t->parent;
		p->part[t->slot] = std::move(t->result);
		if (p->pending.fetch_sub(1) != 1) return;
		p->result = combine(p->part[0], p->part[1], p->part[2], p->a.size());
		// if we finished, now we "return" so we go to the parent
		t = p;
	}
	done.count_down();						// reached the root
}

void run(Task* t, int depth, ThreadPool& pool, std::latch& done) {
	if (depth == 0 || t->a.size() <= CUTOFF) {
		t->result = karatsuba(t->a, t->b);				// the sequential algorithm
		finish(t, done);
		return;
	}
	Split s = makeSplit(t->a, t->b);
	vector<long>* in[3][2] = {{&s.low1, &s.low2}, {&s.high1, &s.high2}, {&s.sum1, &s.sum2}};
	for (int i = 0; i < 3; i++) {
		auto k = std::make_unique<Task>();
		k->a = std::move(*in[i][0]);
		k->b = std::move(*in[i][1]);
		k->parent = t;
		k->slot = i;
		t->kids[i] = std::move(k);
	}
	for (int i = 0; i < 3; i++) {                       // the recursive calls become jobs
		Task* kid = t->kids[i].get();
		pool.QueueJob([kid, depth, &pool, &done] { run(kid, depth - 1, pool, done); });
	}
}

vector<long> karatsubaParallel(const vector<long>& a, const vector<long>& b, ThreadPool& pool, int depth = 3) {
	Task root;
	root.a = a;
	root.b = b;
	std::latch done(1);
	pool.QueueJob([&] { run(&root, depth, pool, done); });
	done.wait();
	return std::move(root.result);
}

vector<long> multiplyPolynomials(const vector<int>& p1, const vector<int>& p2) {
	size_t n = 1;
	while (n < std::max(p1.size(), p2.size())) n <<= 1;   // next power of 2

	vector<long> a(p1.begin(), p1.end()), b(p2.begin(), p2.end());
	a.resize(n, 0);
	b.resize(n, 0);

	vector<long> r = karatsuba(a, b);
	r.resize(p1.size() + p2.size() - 1);
	return r;
}

int main(const int args, char** argv) {
	// being that the polynomials could be really large, I will read them from a file
	if (args != 3) {
		std::cerr << "Usage: " << argv[0] << " polynomials_file_one polynomials_file_two" << std::endl;
		return 1;
	}

	auto polynomial_one = vector<long>();
	auto polynomial_two = vector<long>();
	auto threadPool = ThreadPool();
	readPolynomials(argv[1], polynomial_one);
	readPolynomials(argv[2], polynomial_two);

	const auto t0 = std::chrono::high_resolution_clock::now();
	threadPool.Start();
	auto product_of_poly = karatsubaParallel(polynomial_one, polynomial_two, threadPool);
	const auto t1 = std::chrono::high_resolution_clock::now();

	// const auto t0 = std::chrono::high_resolution_clock::now();
	// auto product_of_poly = multiplyPolynomials(polynomial_one, polynomial_two);
	// const auto t1 = std::chrono::high_resolution_clock::now();


	const std::chrono::duration<double, std::milli> diff = t1 - t0;
	std::cout << diff.count() << std::endl;
	// std::cout << "Execution time: " << diff.count() << " seconds" << std::endl;
	// std::cout << "The product of:\n";
	// print_vector(polynomial_one);
	// print_vector(polynomial_two);
	// std::cout << "is:\n";
	// print_vector(product_of_poly);
	return 0;
}
