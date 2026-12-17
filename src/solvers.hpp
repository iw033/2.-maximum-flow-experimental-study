#pragma once
#include "graph.hpp"
#include <limits>

// Textbook Edmonds-Karp: shortest augmenting path by BFS. O(V E^2).
inline Cap edmonds_karp(const Graph& g, std::vector<Cap>& r) {
    Cap flow = 0;
    std::vector<int> par(g.n), q(g.n);
    while (true) {
        std::fill(par.begin(), par.end(), -1);
        int h = 0, tail = 0; q[tail++] = g.s;
        while (h < tail && par[g.t] < 0) {
            int u = q[h++];
            for (int a = g.first[u]; a < g.first[u + 1]; a++) {
                int v = g.head[a];
                if (r[a] > 0 && par[v] < 0 && v != g.s) { par[v] = a; q[tail++] = v; }
            }
        }
        if (par[g.t] < 0) return flow;
        Cap d = std::numeric_limits<Cap>::max();
        for (int v = g.t; v != g.s; v = g.head[g.rev[par[v]]]) d = std::min(d, r[par[v]]);
        for (int v = g.t; v != g.s; v = g.head[g.rev[par[v]]]) { r[par[v]] -= d; r[g.rev[par[v]]] += d; }
        flow += d;
    }
}

// Dinic: BFS level graph + iterative DFS with current-arc pointers. O(V^2 E).
inline Cap dinic(const Graph& g, std::vector<Cap>& r) {
    Cap flow = 0;
    std::vector<int> level(g.n), cur(g.n), q(g.n), path;
    while (true) {
        std::fill(level.begin(), level.end(), -1);
        int h = 0, tail = 0; q[tail++] = g.s; level[g.s] = 0;
        while (h < tail) {
            int u = q[h++];
            for (int a = g.first[u]; a < g.first[u + 1]; a++)
                if (r[a] > 0 && level[g.head[a]] < 0) { level[g.head[a]] = level[u] + 1; q[tail++] = g.head[a]; }
        }
        if (level[g.t] < 0) return flow;
        std::copy(g.first.begin(), g.first.end() - 1, cur.begin());
        path.clear(); int u = g.s;
        while (true) {
            if (u == g.t) {
                Cap d = std::numeric_limits<Cap>::max();
                for (int a : path) d = std::min(d, r[a]);
                for (int a : path) { r[a] -= d; r[g.rev[a]] += d; }
                flow += d; path.clear(); u = g.s;
                continue;
            }
            int& a = cur[u];
            while (a < g.first[u + 1] && !(r[a] > 0 && level[g.head[a]] == level[u] + 1)) a++;
            if (a < g.first[u + 1]) { path.push_back(a); u = g.head[a]; }
            else {
                if (u == g.s) break;
                level[u] = -1;                     // dead end
                u = g.head[g.rev[path.back()]]; path.pop_back(); cur[u]++;
            }
        }
    }
}

// Highest-label push-relabel with optional gap and global relabeling.
struct PushRelabel {
    const Graph& g; std::vector<Cap>& r;
    bool use_gap, use_global; double freq;
    int n, top = 0; long long work = 0;
    std::vector<int> d, cur, q;
    std::vector<Cap> ex;
    std::vector<std::vector<int>> bucket;   // active nodes by label
    std::vector<std::vector<int>> layer;    // all nodes with label < n, for the gap heuristic
    std::vector<int> pos;                   // index of each node inside its layer
    int dmax = 0;                           // highest non-empty layer
    int target = 0, other = 0;              // phase 1: (sink, source); phase 2: swapped

    PushRelabel(const Graph& g_, std::vector<Cap>& r_, bool gap, bool global, double f)
        : g(g_), r(r_), use_gap(gap), use_global(global), freq(f), n(g_.n),
          d(n, 0), cur(n), q(n), ex(n, 0), bucket(n), layer(n), pos(n, 0) {}

    void activate(int v) {
        if (v != g.s && v != g.t && ex[v] > 0 && d[v] < n) { bucket[d[v]].push_back(v); top = std::max(top, d[v]); }
    }
    void add(int v) {
        if (d[v] < n) { pos[v] = layer[d[v]].size(); layer[d[v]].push_back(v); dmax = std::max(dmax, d[v]); }
    }
    void remove(int v) {
        if (d[v] >= n) return;
        auto& l = layer[d[v]];
        pos[l.back()] = pos[v]; l[pos[v]] = l.back(); l.pop_back();
    }
    void global_relabel() {                 // exact distances to target in the residual graph
        std::fill(d.begin(), d.end(), n);
        int h = 0, tail = 0; q[tail++] = target; d[target] = 0;
        while (h < tail) {
            int u = q[h++];
            for (int a = g.first[u]; a < g.first[u + 1]; a++) {
                int v = g.head[a];
                if (d[v] == n && v != other && r[g.rev[a]] > 0) { d[v] = d[u] + 1; q[tail++] = v; }
            }
        }
        reindex();
    }
    void reindex() {
        for (auto& b : bucket) b.clear();
        for (auto& l : layer) l.clear();
        top = 0; dmax = 0;
        for (int v = 0; v < n; v++) { add(v); cur[v] = g.first[v]; activate(v); }
    }
    // No node has label k < n: lift every node above it. Cost is proportional to the nodes moved.
    void gap(int k) {
        for (int h = k + 1; h <= dmax; h++) {
            for (int v : layer[h]) d[v] = n;
            layer[h].clear();
        }
        dmax = k - 1;
    }
    void push(int u, int a, Cap amount) {
        int v = g.head[a];
        r[a] -= amount; r[g.rev[a]] += amount; ex[u] -= amount;
        bool was_idle = ex[v] == 0;
        ex[v] += amount;
        if (was_idle) activate(v);
    }
    void discharge(int u) {
        while (ex[u] > 0) {
            if (cur[u] == g.first[u + 1]) {          // relabel
                int old = d[u], best = n;
                for (int a = g.first[u]; a < g.first[u + 1]; a++)
                    if (r[a] > 0) best = std::min(best, d[g.head[a]] + 1);
                work += g.first[u + 1] - g.first[u] + 12;
                remove(u); d[u] = best; cur[u] = g.first[u];
                bool empty = old < n && layer[old].empty();
                add(u);
                if (use_gap && empty) gap(old);
                if (d[u] >= n) return;          // cannot reach the target in this phase
                activate(u); return;
            }
            int a = cur[u];
            if (r[a] > 0 && d[u] == d[g.head[a]] + 1) push(u, a, std::min(ex[u], r[a]));
            else cur[u]++;
        }
    }
    void phase(int to, int from) {
        target = to; other = from; work = 0;
        if (use_global) global_relabel();
        else { std::fill(d.begin(), d.end(), 0); d[other] = n; reindex(); }
        long long limit = (long long)(freq * (6.0 * n + g.head.size() / 2));
        while (true) {
            while (top > 0 && bucket[top].empty()) top--;
            if (bucket[top].empty()) break;
            int u = bucket[top].back(); bucket[top].pop_back();
            if (d[u] != top || ex[u] == 0) continue;   // stale entry
            discharge(u);
            if (use_global && work > limit) { work = 0; global_relabel(); }
        }
    }
    Cap run() {
        for (int a = g.first[g.s]; a < g.first[g.s + 1]; a++) {
            Cap c = r[a]; if (c == 0) continue;
            r[a] = 0; r[g.rev[a]] += c; ex[g.head[a]] += c;
        }
        phase(g.t, g.s);                    // maximum preflow
        phase(g.s, g.t);                    // return the remaining excess to the source
        return ex[g.t];
    }
};

// Checks that the residual capacities r describe a maximum flow of value `flow`.
inline bool verify(const Graph& g, const std::vector<Cap>& r, Cap flow) {
    for (int u = 0; u < g.n; u++) {
        Cap out = 0;
        for (int a = g.first[u]; a < g.first[u + 1]; a++) {
            if (r[a] < 0) return false;
            out += g.cap[a] - r[a];             // skew-symmetric net flow
        }
        if (u == g.s ? out != flow : u == g.t ? out != -flow : out != 0) return false;
    }
    std::vector<char> seen(g.n, 0); std::vector<int> st{g.s}; seen[g.s] = 1;
    while (!st.empty()) {
        int u = st.back(); st.pop_back();
        for (int a = g.first[u]; a < g.first[u + 1]; a++)
            if (r[a] > 0 && !seen[g.head[a]]) { seen[g.head[a]] = 1; st.push_back(g.head[a]); }
    }
    return !seen[g.t];
}

