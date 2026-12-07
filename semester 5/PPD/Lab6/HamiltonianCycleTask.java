import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Random;
import java.util.concurrent.ForkJoinPool;
import java.util.concurrent.RecursiveTask;
import java.util.concurrent.atomic.AtomicReference;

public class HamiltonianCycleTask extends RecursiveTask<int[]> {
    private final int[][] adj;
    private final int n;
    private final int[] path;
    private final int length;
    private final int parallelDepth;
    private final AtomicReference<int[]> result;      // null until a cycle is found

    public HamiltonianCycleTask(int[][] adj, int[] path, int length, int parallelDepth, AtomicReference<int[]> result) {
        this.adj = adj;
        this.n = adj.length;
        this.path = path;
        this.length = length;
        this.parallelDepth = parallelDepth;
        this.result = result;
    }

    @Override
    protected int[] compute() {
        if (result.get() != null) return null;        // someone already found a cycle

        if (length >= parallelDepth) {                // plain sequential search
            boolean[] visited = new boolean[n];
            for (int i = 0; i < length; i++)
                visited[path[i]] = true;
            return dfs(path, visited, length) ? result.get() : null;
        }

        int last = path[length - 1];
        List<Integer> candidates = new ArrayList<>();
        for (int v = 0; v < n; v++) {
            if (adj[last][v] == 1 && !contains(path, length, v)) candidates.add(v);
        }
        if (candidates.isEmpty()) return null;

        // fork all candidates except the last, compute the last one in this thread
        List<HamiltonianCycleTask> forked = new ArrayList<>();
        for (int i = 0; i < candidates.size() - 1; i++) {
            forked.add(child(candidates.get(i)));
        }
        for (HamiltonianCycleTask t : forked) t.fork();

        int[] found = child(candidates.getLast()).compute();

        for (HamiltonianCycleTask t : forked) {
            int[] r = t.join();
            if (found == null) found = r;
        }
        return found;
    }

    private HamiltonianCycleTask child(int vertex) {
        int[] newPath = Arrays.copyOf(path, n);       // each task owns its path
        newPath[length] = vertex;
        return new HamiltonianCycleTask(adj, newPath, length + 1, parallelDepth, result);
    }

    private static boolean contains(int[] p, int len, int v) {
        for (int i = 0; i < len; i++) if (p[i] == v) return true;
        return false;
    }

    // sequential backtracking, same as your recursiveHC, with an early exit flag check
    private boolean dfs(int[] p, boolean[] visited, int len) {
        if (result.get() != null) return false;

        if (len == n) {
            if (adj[p[n - 1]][p[0]] == 1) {
                result.compareAndSet(null, Arrays.copyOf(p, n));
                return true;
            }
            return false;
        }

        int last = p[len - 1];
        for (int v = 0; v < n; v++) {
            if (!visited[v] && adj[last][v] == 1) {
                visited[v] = true;
                p[len] = v;
                if (dfs(p, visited, len + 1)) return true;
                visited[v] = false;
            }
        }
        return false;
    }

    public static int[] solve(int[][] adj, int threads, int parallelDepth) {
        AtomicReference<int[]> result = new AtomicReference<>(null);
        int[] path = new int[adj.length];
        path[0] = 0;                                  // fix the start vertex, like your version

        ForkJoinPool pool = new ForkJoinPool(threads);
        try {
            return pool.invoke(new HamiltonianCycleTask(adj, path, 1, parallelDepth, result));
        } finally {
            pool.shutdown();
        }
    }

    static int[][] makeRandomGraph(int n, double density, long seed) {
        int[][] m = new int[n][n];
        Random rng = new Random(seed);
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (rng.nextDouble() < density)
                    m[i][j] = m[j][i] = 1;   // undirected, symmetric
        return m;
    }

    public static void main(String[] args) {
        int n = 100;
        int[][] adj = makeRandomGraph(n, 0.3, 42);
        int threads = Runtime.getRuntime().availableProcessors();

        long start = System.nanoTime();
        int[] cycle = solve(adj, threads, 3);
        long stop = System.nanoTime();

        if (cycle == null) {
            System.out.println("No cycle found... :((");
        } else {
            for (int v : cycle) System.out.print(v + " ");
            System.out.println(cycle[0]);
        }
        System.out.println((stop - start) / 1000 + " microseconds");
    }
}