#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
using Cap = long long;
struct Input { int u, v; Cap c; };

// Residual graph in CSR form. Arcs of node u are first[u] .. first[u+1]-1.
struct Graph {
    int n = 0, s = 0, t = 0;
    std::vector<int> first, head, rev;
    std::vector<Cap> cap;
};

inline Graph build(int n, int s, int t, const std::vector<Input>& in) {
    Graph g; g.n = n; g.s = s; g.t = t;
    g.first.assign(n + 1, 0);
    for (auto& e : in) { g.first[e.u + 1]++; g.first[e.v + 1]++; }
    for (int i = 0; i < n; i++) g.first[i + 1] += g.first[i];
    size_t m = 2 * in.size();
    g.head.resize(m); g.rev.resize(m); g.cap.resize(m);
    std::vector<int> pos(g.first.begin(), g.first.end() - 1);
    for (auto& e : in) {
        int a = pos[e.u]++, b = pos[e.v]++;
        g.head[a] = e.v; g.cap[a] = e.c; g.rev[a] = b;
        g.head[b] = e.u; g.cap[b] = 0;   g.rev[b] = a;
    }
    return g;
}

// DIMACS max-flow format ("p max", "n id s|t", "a u v cap"), 1-based ids.
inline Graph read_dimacs(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) throw std::runtime_error("cannot open " + path);
    char line[256]; int n = 0, s = -1, t = -1; long long m = 0;
    std::vector<Input> in;
    while (std::fgets(line, sizeof line, f)) {
        if (line[0] == 'p') { std::sscanf(line, "p max %d %lld", &n, &m); in.reserve(m); }
        else if (line[0] == 'n') { int id; char k; std::sscanf(line, "n %d %c", &id, &k); (k == 's' ? s : t) = id - 1; }
        else if (line[0] == 'a') {
            int u, v; Cap c;
            if (std::sscanf(line, "a %d %d %lld", &u, &v, &c) != 3 || u < 1 || v < 1 || u > n || v > n || c < 0)
                throw std::runtime_error("bad arc line");
            if (u != v) in.push_back({u - 1, v - 1, c});
        }
    }
    std::fclose(f);
    if (n < 2 || s < 0 || t < 0 || s == t) throw std::runtime_error("bad DIMACS header");
    return build(n, s, t, in);
}
