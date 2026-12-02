#include <fstream>
#include <iostream>

#include "ThreadPool.hpp"
using std::vector;

void calculate(const int k, const vector<int>& poly_one, const vector<int>& poly_two, vector<long>& product) {
	const int n = static_cast<int>(poly_one.size());
	const int m = static_cast<int>(poly_two.size());

	const int start = std::max(0, k - m + 1);
	const int end = std::min(k, n - 1);

	long sum = 0;
	for (int i = start; i <= end; i++) {
		sum += static_cast<long>(poly_one[i]) * poly_two[k - i];
	}
	product[k] = sum;
}

void readPolynomials(const char* polynomialsFile, vector<int>& polynomials) {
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

int main(const int args, char** argv) {
	// being that the polynomials could be really large, I will read them from a file
	if (args != 3) {
		std::cerr << "Usage: " << argv[0] << " polynomials_file_one polynomials_file_two" << std::endl;
		return 1;
	}

	auto polynomial_one = vector<int>();
	auto polynomial_two = vector<int>();
	auto threadPool = ThreadPool();
	readPolynomials(argv[1], polynomial_one);
	readPolynomials(argv[2], polynomial_two);

	const size_t size = polynomial_one.size() + polynomial_two.size() - 1;	auto product_of_poly = vector<long>(size);

	// const auto t0 = std::chrono::high_resolution_clock::now();
	// threadPool.Start();
	// for (int i = 0; i < size; i++) {
	// 	threadPool.QueueJob([&, i] {
	// 		calculate(i, polynomial_one, polynomial_two, product_of_poly);
	// 	});
	// }
	// threadPool.Stop();
	// const auto t1 = std::chrono::high_resolution_clock::now();

	const auto t0 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < polynomial_one.size(); i++) {
		for (int j = 0; j < polynomial_two.size(); j++) {
			product_of_poly[i + j] += polynomial_one[i] * polynomial_two[j];
		}
	}
	const auto t1 = std::chrono::high_resolution_clock::now();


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