#pragma once
#include "structures.hpp"

constexpr double Threshold = 0.70;

class Graph {
    Index n;
    Array<double> weights;
    static Index square(Index size) {
        if (size && size > Index(-1)/size) throw std::length_error("graph too large");
        return size*size;
    }
    void dfs(Index u, Index group, Array<Index>& labels) const {
        labels[u] = group;
        for (Index v = 0; v < n; ++v)
            if (!labels[v] && weight(u,v) >= Threshold) dfs(v, group, labels);
    }
public:
    explicit Graph(Index size) : n(size), weights(square(size)) {}
    void connect(Index u, Index v, double score) {
        weights[u*n+v] = weights[v*n+u] = score;
    }
    double weight(Index u, Index v) const { return weights[u*n+v]; }

    Index components(Array<Index>& labels) const {
        Index groups = 0;
        for (Index u = 0; u < n; ++u) labels[u] = 0;
        for (Index u = 0; u < n; ++u)
            if (!labels[u]) dfs(u, ++groups, labels);
        return groups;
    }

    bool shortest(Index source, Index goal, Array<Index>& parent) const {
        Queue pending;
        for (Index i = 0; i < n; ++i) parent[i] = n;
        parent[source] = source;
        pending.push(source);
        while (!pending.empty()) {
            Index u = pending.pop();
            if (u == goal) return true;
            for (Index v = 0; v < n; ++v) {
                if (parent[v] == n && weight(u,v) >= Threshold) {
                    parent[v] = u;
                    pending.push(v);
                }
            }
        }
        return false;
    }

    // Max-min Dijkstra on the complete graph, including zero-weight edges.
    double widest(Index source, Index goal, Array<Index>& parent) const {
        Array<double> width(n);
        Array<bool> done(n);
        width[source] = 1;
        for (Index i = 0; i < n; ++i) parent[i] = n;
        parent[source] = source;
        for (Index step = 0; step < n; ++step) {
            Index u = n;
            for (Index i = 0; i < n; ++i)
                if (!done[i] && (u == n || width[i] > width[u])) u = i;
            if (u == goal) break;
            done[u] = true;
            for (Index v = 0; v < n; ++v) {
                if (done[v]) continue;
                double edge = weight(u,v);
                double candidate = width[u] < edge ? width[u] : edge;
                // A first visit also assigns a parent to a zero-width path.
                if (parent[v] == n || candidate > width[v]) {
                    width[v] = candidate;
                    parent[v] = u;
                }
            }
        }
        return width[goal];
    }
};
