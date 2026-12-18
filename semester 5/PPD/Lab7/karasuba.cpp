#include <mpi.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <utility>
#include <chrono>

using std::vector;

constexpr int THRESHOLD = 32;

vector<long> naive(const vector<long> & a, const vector<long> & b) {
    vector<long> r(a.size() + b.size() - 1, 0);
    for (size_t i = 0; i < a.size(); ++i)
        for (size_t j = 0; j < b.size(); ++j)
            r[i + j] += a[i] * b[j];
    return r;
}

/// z0 = low*low,
/// z2 = high*high
/// z1 = (low+high)*(low+high) - z0 - z2
vector<long> assemble(const vector<long> & z0, vector<long> z1, const vector<long> & z2, const int n) {
    const int half = n / 2;
    for (size_t i = 0; i < z1.size(); ++i) z1[i] -= z0[i] + z2[i];

    vector<long> r(2 * n - 1, 0);
    for (size_t i = 0; i < z0.size(); ++i) r[i] += z0[i];
    for (size_t i = 0; i < z1.size(); ++i) r[i + half] += z1[i];
    for (size_t i = 0; i < z2.size(); ++i) r[i + 2 * half] += z2[i];
    return r;
}

void split(const vector<long> & a, vector<long> & lo, vector<long> & hi, vector<long> & sum) {
    const size_t half = a.size() / 2;
    lo.assign(a.begin(), a.begin() + half);
    hi.assign(a.begin() + half, a.end());
    sum.resize(half);
    for (size_t i = 0; i < half; ++i) sum[i] = lo[i] + hi[i];
}

vector<long> karatsuba(const vector<long> & a, const vector<long> & b) {
    const int n = static_cast<int>(a.size());
    if (n <= THRESHOLD) return naive(a, b);

    vector<long> a0, a1, as, b0, b1, bs;
    split(a, a0, a1, as);
    split(b, b0, b1, bs);

    vector<long> z0 = karatsuba(a0, b0);
    vector<long> z2 = karatsuba(a1, b1);
    vector<long> z1 = karatsuba(as, bs);
    return assemble(z0, z1, z2, n);
}

void expand(const vector<long> & a, const vector<long> & b, const int depth, vector<std::pair<vector<long> , vector<long> >>& tasks) {
    if (depth == 0) {
        tasks.emplace_back(a, b);
        return;
    }
    vector<long> a0, a1, as, b0, b1, bs;
    split(a, a0, a1, as);
    split(b, b0, b1, bs);
    expand(a0, b0, depth - 1, tasks);   // z0
    expand(a1, b1, depth - 1, tasks);   // z2
    expand(as, bs, depth - 1, tasks);   // z1
}

vector<long> combine(const int n, const int depth, const vector<vector<long> >& results, size_t& idx) {
    if (depth == 0) return results[idx++];
    vector<long> z0 = combine(n / 2, depth - 1, results, idx);
    vector<long> z2 = combine(n / 2, depth - 1, results, idx);
    vector<long> z1 = combine(n / 2, depth - 1, results, idx);
    return assemble(z0, z1, z2, n);
}

void worker(const int me, const int nr_process) {
    int meta[2];   // {number of tasks, size of each task}
    MPI_Bcast(meta, 2, MPI_INT, 0, MPI_COMM_WORLD);
    const int total_tasks = meta[0];
    const int len = meta[1];

    for (int t = me; t < total_tasks; t += nr_process) {
        vector<long> buf(2 * len);
        MPI_Recv(buf.data(), 2 * len, MPI_LONG, 0, t, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        vector<long> a(buf.begin(), buf.begin() + len);
        vector<long> b(buf.begin() + len, buf.end());
        vector<long> r = karatsuba(a, b);

        MPI_Send(r.data(), static_cast<int>(r.size()), MPI_LONG, 0, t, MPI_COMM_WORLD);
    }
}


vector<long> generate(const int n) {
    vector<long> p(n);
    for (auto& x : p) x = rand() % 10;
    return p;
}

void master(const int n, const int m, const int nr_process) {
    vector<long> poly_one = generate(n);
    vector<long> poly_two = generate(m);

    // pad both to the same power-of-two size
    int N = 1;
    while (N < std::max(n, m)) N *= 2;
    vector<long> a = poly_one, b = poly_two;
    a.resize(N, 0);
    b.resize(N, 0);

    // smallest depth D with 3^D >= nr_process
    int depth = 0, total_tasks = 1;
    while (total_tasks < nr_process && (N >> (depth + 1)) >= 1) {
        ++depth;
        total_tasks *= 3;
    }
    const int len = N >> depth;

    std::chrono::high_resolution_clock::time_point start = std::chrono::high_resolution_clock::now();;

    int meta[2] = {total_tasks, len};
    MPI_Bcast(meta, 2, MPI_INT, 0, MPI_COMM_WORLD);

    vector<std::pair<vector<long> , vector<long> >> tasks;
    expand(a, b, depth, tasks);

    vector<MPI_Request> reqs;
    reqs.reserve(2 * total_tasks);

    vector<vector<long> > results(total_tasks);
    for (int t = 0; t < total_tasks; ++t) {
        const int src = t % nr_process;
        if (src == 0) continue;
        results[t].resize(2 * len - 1);
        reqs.emplace_back();
        MPI_Irecv(results[t].data(), 2 * len - 1, MPI_LONG, src, t, MPI_COMM_WORLD, &reqs.back());
    }

    vector<vector<long> > sendbufs(total_tasks);
    for (int t = 0; t < total_tasks; ++t) {
        const int dest = t % nr_process;
        if (dest == 0) continue;
        sendbufs[t] = tasks[t].first;
        sendbufs[t].insert(sendbufs[t].end(), tasks[t].second.begin(), tasks[t].second.end());
        reqs.emplace_back();
        MPI_Isend(sendbufs[t].data(), 2 * len, MPI_LONG, dest, t, MPI_COMM_WORLD, &reqs.back());
    }

    for (int t = 0; t < total_tasks; t += nr_process)
        results[t] = karatsuba(tasks[t].first, tasks[t].second);

    MPI_Waitall(static_cast<int>(reqs.size()), reqs.data(), MPI_STATUSES_IGNORE);

    size_t idx = 0;
    vector<long>  product = combine(N, depth, results, idx);

    const std::chrono::duration<double, std::milli> diff = std::chrono::high_resolution_clock::now() - start;

    // verification against the O(n^2) method
    const vector<long>  expected = naive(poly_one, poly_two);
    bool ok = true;
    for (size_t i = 0; i < expected.size() && ok; ++i)
        if (product[i] != expected[i]) ok = false;

    if (ok) std::cout << diff.count() << " ms" << std::endl;
    else std::cout << "WRONG RESULT" << std::endl;
}

int main(const int argc, const char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <size_one> <size_two>" << std::endl;
        return EXIT_FAILURE;
    }

    MPI_Init(nullptr, nullptr);
    int me, nr_process;
    MPI_Comm_rank(MPI_COMM_WORLD, &me);
    MPI_Comm_size(MPI_COMM_WORLD, &nr_process);

    if (me == 0) master(atoi(argv[1]), atoi(argv[2]), nr_process);
    else worker(me, nr_process);

    MPI_Finalize();
    return 0;
}