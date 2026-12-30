#pragma once
#include "structures.hpp"
#include <fstream>
#include <filesystem>

constexpr Index K = 3;

inline bool separator(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

// Two scans of the in-memory text allow exact allocation without a vector.
struct Text {
    Index rows = 0, words = 0;
    string bytes;
    bool read(const std::filesystem::path& path) {
        std::ifstream input(path, std::ios::binary);
        if (!input) return false;
        char c;
        bool inWord = false;
        while (input.get(c)) {
            bytes += c;
            if (c == '\n') ++rows;
            if (!separator(c) && !inWord) ++words;
            inWord = !separator(c);
        }
        if (!bytes.empty() && bytes.back() != '\n') ++rows;
        return input.eof() && !input.bad();
    }
};

struct Document {
    Index n;
    Array<string> lines;
    HashSet grams;

    explicit Document(const Text& t) : n(t.rows), lines(n), grams(t.words + 1) {
        Index start = 0, row = 0;
        const string& s = t.bytes;
        while (start < s.size()) {
            Index end = start;
            while (end < s.size() && s[end] != '\n') ++end;
            Index stop = end;
            if (end < s.size() && stop > start && s[stop-1] == '\r') --stop;
            lines[row++] = s.substr(start, stop-start);
            start = end+1;
        }
        string window[K];
        Index seen = 0, i = 0;
        while (i < s.size()) {
            if (separator(s[i])) { ++i; continue; }
            start = i;
            while (i < s.size() && !separator(s[i])) ++i;
            window[seen % K] = s.substr(start, i-start);
            ++seen;
            if (seen < K) continue;
            string key = window[seen % K];
            for (Index j = 1; j < K; ++j) {
                key += ' ';
                key += window[(seen+j) % K];
            }
            grams.add(key);
        }
    }
};

inline double jaccard(const Document& a, const Document& b) {
    Index shared = a.grams.common(b.grams);
    Index total = a.grams.size() + b.grams.size() - shared;
    // No evidence from either file when both have fewer than K words.
    return total ? double(shared) / total : 0.0;
}

struct LineScores { double lcs, edit; };

inline LineScores compareLines(const Document& a, const Document& b) {
    const Index n = a.n, m = b.n, longer = n > m ? n : m;
    if (!longer) return {1, 1};
    if (n+1 > Index(-1)/(m+1)) throw std::length_error("DP table too large");
    // Reuse the same contiguous (n+1) by (m+1) table for both algorithms.
    Array<Index> cells((n+1)*(m+1));
    auto dp = [&](Index i, Index j) -> Index& { return cells[i*(m+1)+j]; };
    for (Index i = 1; i <= n; ++i) {
        for (Index j = 1; j <= m; ++j) {
            if (a.lines[i-1] == b.lines[j-1]) dp(i,j) = dp(i-1,j-1)+1;
            else dp(i,j) = dp(i-1,j) > dp(i,j-1) ? dp(i-1,j) : dp(i,j-1);
        }
    }
    double lcs = double(dp(n,m))/longer;
    for (Index i = 0; i <= n; ++i) dp(i,0) = i;
    for (Index j = 0; j <= m; ++j) dp(0,j) = j;
    for (Index i = 1; i <= n; ++i) {
        for (Index j = 1; j <= m; ++j) {
            if (a.lines[i-1] == b.lines[j-1]) dp(i,j) = dp(i-1,j-1);
            else {
                Index best = dp(i-1,j);
                if (dp(i,j-1) < best) best = dp(i,j-1);
                if (dp(i-1,j-1) < best) best = dp(i-1,j-1);
                dp(i,j) = 1 + best;
            }
        }
    }
    return {lcs, 1.0 - double(dp(n,m))/longer};
}
