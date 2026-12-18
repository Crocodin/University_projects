#include <mpi.h>
#include <iostream>
#include <vector>
#include <fstream>
#include <chrono>
#include <algorithm>

using std::vector;

long calculate(const int k, const vector<int>& poly_one, const vector<int>& poly_two) {
	const int n = static_cast<int>(poly_one.size());
	const int m = static_cast<int>(poly_two.size());

	const int start = std::max(0, k - m + 1);
	const int end = std::min(k, n - 1);

	long sum = 0;
	for (int i = start; i <= end; i++) {
		sum += static_cast<long>(poly_one[i]) * poly_two[k - i];
	}
	return sum;
}

void calculate() {
	MPI_Status status;

	int nr_process;
	MPI_Comm_size(MPI_COMM_WORLD, &nr_process);

	int n;
	MPI_Recv(&n, 1, MPI_INT, 0, 2, MPI_COMM_WORLD, &status);
	std::vector<int> poly_one;
	poly_one.resize(n);
	MPI_Recv(poly_one.data(), n, MPI_INT, 0, 2, MPI_COMM_WORLD, &status);

	int m;
	MPI_Recv(&m, 1, MPI_INT, 0, 3, MPI_COMM_WORLD, &status);
	std::vector<int> poly_two;
	poly_two.resize(m);
	MPI_Recv(poly_two.data(), m, MPI_INT, 0, 3, MPI_COMM_WORLD, &status);

	const int operation_per_process = (n + m -1) / nr_process;
	for (int i = 0; i < operation_per_process; i++) {
		int k;
		MPI_Recv(&k, 1, MPI_INT, 0, 1, MPI_COMM_WORLD, &status);

		long sum = calculate(k, poly_one, poly_two);
		MPI_Send(&k, 1, MPI_INT, 0, 0, MPI_COMM_WORLD);
		MPI_Send(&sum, 1, MPI_LONG, 0, 0, MPI_COMM_WORLD);
	}
}

std::vector<int> generate(const int n) {
	auto polynomials = std::vector<int>();
	for (int i = 0; i < n; ++ i) polynomials.push_back(rand() % 10);
	return polynomials;
}

void send_to_process(const int process, const std::vector<int>& a, const std::vector<int>& b) {
	int aux = a.size();
	MPI_Send(&aux, 1, MPI_INT, process, 2, MPI_COMM_WORLD);
	MPI_Send(a.data(), a.size(), MPI_INT, process, 2, MPI_COMM_WORLD);
	aux = b.size();
	MPI_Send(&aux, 1, MPI_INT, process, 3, MPI_COMM_WORLD);
	MPI_Send(b.data(), b.size(), MPI_INT, process, 3, MPI_COMM_WORLD);

}

int main(const int argc, char **argv) {
	if (argc != 3) {
		std::cerr << "Usage: " << argv[0] << " <size_one> <size_two>" << std::endl;
		return EXIT_FAILURE;
	}

	MPI_Init(nullptr, nullptr);
	int me;
	MPI_Comm_rank(MPI_COMM_WORLD, &me);

	int nr_process;
	MPI_Comm_size(MPI_COMM_WORLD, &nr_process);


	if (me == 0) {
		int n = atoi(argv[1]), m = atoi(argv[2]);
		auto poly_one = generate(n);
		auto poly_two = generate(m);

		int size = n + m - 1;
		auto product = vector<long>(size);

		int operations_per_process = size / nr_process;
		int k = 0;

		std::chrono::high_resolution_clock::time_point start_time = std::chrono::high_resolution_clock::now();
		for (int process = 1; process < nr_process; ++ process) {
			send_to_process(process, poly_one, poly_two);
			for (int i = 0; i < operations_per_process; ++ i) {
				MPI_Send(&k, 1, MPI_INT, process, 1, MPI_COMM_WORLD);
				++k;
			}
		}

		int k_aux = k; // this happens if size % nr_process != 0
		while (k != size) {
			product[k] = calculate(k, poly_one, poly_two);
			++k;
		}

		MPI_Status status;
		for (int i = 0; i < k_aux; ++ i) {
			int k_poz;
			MPI_Recv(&k_poz, 1, MPI_INT, MPI_ANY_SOURCE, 0, MPI_COMM_WORLD, &status);
			MPI_Recv(&product[k_poz], 1, MPI_LONG, status.MPI_SOURCE, 0, MPI_COMM_WORLD, &status);
		}

		std::chrono::high_resolution_clock::time_point end_time = std::chrono::high_resolution_clock::now();

		auto product_of_poly = vector<long>(size);
		for (int i = 0; i < poly_one.size(); i++) {
			for (int j = 0; j < poly_two.size(); j++) {
				product_of_poly[i + j] += static_cast<long>(poly_one[i]) * poly_two[j];
			}
		}

		bool stop = false;
		for (int i = 0; i < product_of_poly.size() && !stop; i ++)
			if (product[i] != product_of_poly[i])
				stop = true;

		if (!stop) {
			const std::chrono::duration<double, std::milli> diff = end_time - start_time;
			std::cout << diff.count() << std::endl;
		} else {
			std::cout << "WRONG RESULT" << std::endl;
		}
	} else {
		calculate();
	}
	MPI_Finalize();
}