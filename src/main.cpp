#include "solvers.hpp"
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/boykov_kolmogorov_max_flow.hpp>
#include <boost/graph/push_relabel_max_flow.hpp>
#include <chrono>
#include <cstring>
#include <iostream>
#include <sys/resource.h>
using Clock = std::chrono::steady_clock;
static double since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

// Boost competitors. Graph construction is not timed.
static Cap run_boost(const Graph& g, bool bk, double& sec, bool& ok) {
    using namespace boost;
    using T = adjacency_list_traits<vecS, vecS, directedS>;
    using E = T::edge_descriptor;
    using G = adjacency_list<vecS, vecS, directedS, no_property,
        property<edge_capacity_t, Cap, property<edge_residual_capacity_t, Cap, property<edge_reverse_t, E>>>>;
    G b(g.n);
    auto cap = get(edge_capacity, b); auto res = get(edge_residual_capacity, b); auto rv = get(edge_reverse, b);
    for (int u = 0; u < g.n; u++)
        for (int a = g.first[u]; a < g.first[u + 1]; a++) {
            if (a > g.rev[a]) continue;             // each arc pair once
            int v = g.head[a];
            E x = add_edge(u, v, b).first, y = add_edge(v, u, b).first;
            cap[x] = g.cap[a]; cap[y] = g.cap[g.rev[a]]; rv[x] = y; rv[y] = x;
        }
    std::vector<default_color_type> color(g.n);
    std::vector<E> pred(g.n);
    std::vector<long> dist(g.n);
    auto idx = get(vertex_index, b);
    auto start = Clock::now();
    Cap f = bk ? boykov_kolmogorov_max_flow(b, cap, res, rv,
                     make_iterator_property_map(pred.begin(), idx),
                     make_iterator_property_map(color.begin(), idx),
                     make_iterator_property_map(dist.begin(), idx), idx, g.s, g.t)
               : push_relabel_max_flow(b, g.s, g.t);
    sec = since(start);
    ok = true;          // library result; compared with the other solvers by bench.py
    return f;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: maxflow <ek|dinic|pr|pr-nogap|pr-noglobal|pr-plain|bgl-pr|bgl-bk> <file.max> [--runs N] [--freq F]\n";
        return 2;
    }
    std::string algo = argv[1]; int runs = 5; double freq = 1.0;
    for (int i = 3; i + 1 < argc; i += 2) {
        if (!std::strcmp(argv[i], "--runs")) runs = std::stoi(argv[i + 1]);
        if (!std::strcmp(argv[i], "--freq")) freq = std::stod(argv[i + 1]);
    }
    try {
        Graph g = read_dimacs(argv[2]);
        for (int k = 0; k <= runs; k++) {          // run 0 is the warm-up
            double sec = 0; bool ok = false; Cap f = 0;
            if (algo.rfind("bgl", 0) == 0) {
                if (algo != "bgl-pr" && algo != "bgl-bk") throw std::runtime_error("unknown algorithm");
                f = run_boost(g, algo == "bgl-bk", sec, ok);
            } else {
                std::vector<Cap> r = g.cap;
                auto start = Clock::now();
                if (algo == "ek") f = edmonds_karp(g, r);
                else if (algo == "dinic") f = dinic(g, r);
                else if (algo == "pr" || algo == "pr-nogap" || algo == "pr-noglobal" || algo == "pr-plain") {
                    bool gap = algo == "pr" || algo == "pr-noglobal";
                    bool global = algo == "pr" || algo == "pr-nogap";
                    f = PushRelabel(g, r, gap, global, freq).run();
                } else throw std::runtime_error("unknown algorithm");
                sec = since(start);
                ok = verify(g, r, f);
            }
            if (!ok) { std::cerr << "VERIFICATION FAILED\n"; return 1; }
            rusage u{}; getrusage(RUSAGE_SELF, &u);      // peak memory of the whole process
            if (k) std::printf("%d,%.9f,%lld,%d,%zu,%ld\n", k, sec, f, g.n, g.head.size() / 2, u.ru_maxrss);
        }
    } catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
