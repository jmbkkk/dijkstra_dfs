#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <fstream>
#include <functional>
#include <queue>
#include <random>
#include <string>
#include <vector>
using namespace std;

struct Edge
{
    int to;
    int weight;
};
typedef vector<vector<Edge>> Graph;

const long long INF = LLONG_MAX / 4;

mt19937_64 rng;
uniform_int_distribution<int> weightDist(1, 100);

long long scans = 0;

vector<long long> dist;
vector<int> path;
vector<int> nextEdge;
typedef pair<long long, int> Item;
priority_queue<Item, vector<Item>, greater<Item>> pq;

void prepare(int V, long long startValue)
{
    dist.assign(V, startValue);
    nextEdge.assign(V, 0);
    path.clear();
    while (!pq.empty())
        pq.pop();
    scans = 0;
}

long long dijkstra(const Graph &g, int s, int t)
{
    dist[s] = 0;
    pq.push({0, s});
    while (!pq.empty())
    {
        long long du = pq.top().first;
        int u = pq.top().second;
        pq.pop();
        if (du > dist[u])
            continue;
        if (u == t)
            break;
        for (const Edge &e : g[u])
        {
            scans++;
            if (du + e.weight < dist[e.to])
            {
                dist[e.to] = du + e.weight;
                pq.push({dist[e.to], e.to});
            }
        }
    }
    return dist[t];
}

long long dfs(const Graph &g, int s, int t)
{
    dist[s] = 0;
    path.push_back(s);
    while (!path.empty())
    {
        int u = path.back();
        if (u == t)
            break;
        if (nextEdge[u] == (int)g[u].size())
        {
            path.pop_back();
            continue;
        }
        Edge e = g[u][nextEdge[u]];
        nextEdge[u]++;
        scans++;
        if (dist[e.to] == -1)
        {
            dist[e.to] = dist[u] + e.weight;
            path.push_back(e.to);
        }
    }
    return dist[t];
}

void addEdge(Graph &g, int a, int b, int weight)
{
    g[a].push_back({b, weight});
    g[b].push_back({a, weight});
}

void shuffleNeighbors(Graph &g)
{
    for (auto &list : g)
        shuffle(list.begin(), list.end(), rng);
}

Graph randomGraph(int V, long long m)
{
    Graph g(V);
    vector<bool> used((size_t)V * V, false);
    if (m > (long long)V * (V - 1) / 2)
        m = (long long)V * (V - 1) / 2;

    for (int i = 1; i < V; i++)
    {
        int j = (int)(rng() % i);
        addEdge(g, i, j, weightDist(rng));
        used[(size_t)i * V + j] = used[(size_t)j * V + i] = true;
    }
    long long count = V - 1;
    while (count < m)
    {
        int a = (int)(rng() % V);
        int b = (int)(rng() % V);
        if (a == b || used[(size_t)a * V + b])
            continue;
        addEdge(g, a, b, weightDist(rng));
        used[(size_t)a * V + b] = used[(size_t)b * V + a] = true;
        count++;
    }
    shuffleNeighbors(g);
    return g;
}

Graph gridGraph(int k)
{
    Graph g(k * k);
    for (int row = 0; row < k; row++)
        for (int col = 0; col < k; col++)
        {
            int v = row * k + col;
            if (col + 1 < k)
                addEdge(g, v, v + 1, weightDist(rng));
            if (row + 1 < k)
                addEdge(g, v, v + k, weightDist(rng));
        }
    shuffleNeighbors(g);
    return g;
}

void checkExample()
{
    Graph g(6);
    addEdge(g, 0, 1, 7);
    addEdge(g, 0, 2, 9);
    addEdge(g, 0, 5, 14);
    addEdge(g, 1, 2, 10);
    addEdge(g, 1, 3, 15);
    addEdge(g, 2, 3, 11);
    addEdge(g, 2, 5, 2);
    addEdge(g, 3, 4, 6);
    addEdge(g, 4, 5, 9);

    prepare(6, INF);
    long long byDijkstra = dijkstra(g, 0, 4);
    prepare(6, -1);
    long long byDfs = dfs(g, 0, 4);
    printf("Check: Dijkstra = %lld (expected 20), DFS = %lld (expected 34)\n", byDijkstra, byDfs);
}

typedef chrono::steady_clock Clock;

string num(double x, int digits)
{
    char buf[64];
    snprintf(buf, sizeof buf, "%.*f", digits, x);
    string s = buf;
    replace(s.begin(), s.end(), '.', ',');
    return s;
}

void runSeries(ofstream &out, const string &type, int V, int N, long long m, int k)
{
    double timeD = 0, timeF = 0;   // сумма времени по всем графам, нс
    double scansD = 0, scansF = 0; // сумма просмотренных рёбер
    double costD = 0, costF = 0;   // сумма стоимостей найденных путей
    double ratio = 0;              // сумма отношений «путь DFS / путь Дейкстры»

    for (int rep = -20; rep < N; rep++)
    {
        Graph g = (k > 0) ? gridGraph(k) : randomGraph(V, m);
        int s = 0, t = V - 1;
        if (k == 0)
        {
            s = (int)(rng() % V);
            do
            {
                t = (int)(rng() % V);
            } while (t == s);
        }

        prepare(V, INF);
        auto start1 = Clock::now();
        long long pathD = dijkstra(g, s, t);
        auto end1 = Clock::now();
        double tD = chrono::duration<double, nano>(end1 - start1).count();
        long long scanD = scans;

        prepare(V, -1);
        auto start2 = Clock::now();
        long long pathF = dfs(g, s, t);
        auto end2 = Clock::now();
        double tF = chrono::duration<double, nano>(end2 - start2).count();

        if (rep < 0)
            continue;

        timeD += tD;
        timeF += tF;
        scansD += scanD;
        scansF += scans;
        costD += pathD;
        costF += pathF;
        ratio += (double)pathF / pathD;
    }

    out << type << ';' << V << ';'
        << num(timeD / N / 1000, 2) << ';' << num(timeF / N / 1000, 2) << ';'
        << num(scansD / N, 1) << ';' << num(scansF / N, 1) << ';'
        << num(costD / N, 1) << ';' << num(costF / N, 1) << ';'
        << num(ratio / N, 2) << '\n';
    out.flush();
    printf("%s, V = %d: done\n", type.c_str(), V);
}

int main()
{
    rng.seed(1);
    checkExample();

    ofstream out("results.csv");
    out << "type;V;time_dijkstra_us;time_dfs_us;scans_dijkstra;scans_dfs;"
           "cost_dijkstra;cost_dfs;ratio\n";

    rng.seed(2026);

    for (int V : {10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000})
        runSeries(out, "sparse", V, 500, 3LL * V, 0);

    for (int V : {50, 100, 200, 500, 1000, 2000})
        runSeries(out, "dense", V, 200, (long long)(0.1 * V * (V - 1) / 2), 0);

    for (int k : {3, 5, 7, 10, 14, 20, 32, 45, 71, 100})
        runSeries(out, "grid", k * k, 200, 0, k);

    printf("Finished. Results are in results.csv\n");
    return 0;
}
