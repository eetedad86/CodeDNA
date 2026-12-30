#include "similarity.hpp"
#include "graph.hpp"
#include <iostream>
#include <iomanip>

namespace fs = std::filesystem;
using std::cout;
using std::cerr;

void usage() {
    cout << "Usage:\n"
         << "  codedna analyze <directory>              all scores, ranking and groups\n"
         << "  codedna path <directory> <file1> <file2> shortest chain (Jaccard >= "
         << Threshold*100 << "%)\n"
         << "  codedna widest <directory> <file1> <file2> maximize weakest link (all pairs)\n"
         << "  codedna help                             show this message\n"
         << "Use file names relative to the directory. K = " << K << ".\n";
}

struct File {
    string name;
    Document* code = nullptr;
    File() = default;
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    ~File() { delete code; }
};

Index countFiles(const fs::path& dir) {
    Index count = 0;
    for (const auto& entry : fs::directory_iterator(dir))
        if (entry.is_regular_file()) ++count;
    return count;
}

struct Corpus {
    Array<File> files;
    HashMap ids;
    Index n = 0;

    Corpus(const fs::path& dir, Index capacity) : files(capacity), ids(capacity+1) {
        // Insertion order by filename makes ties and traversal reproducible.
        Index count = 0;
        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            if (count == capacity) throw std::runtime_error("directory changed, retry");
            string name = entry.path().filename().u8string();
            Index pos = count++;
            while (pos && name < files[pos-1].name) {
                files[pos].name = files[pos-1].name;
                --pos;
            }
            files[pos].name = name;
        }
        for (Index i = 0; i < count; ++i) {
            string name = files[i].name;
            Text t;
            if (!t.read(dir / fs::u8path(name))) {
                cerr << "Error: unreadable file " << name << " (skipped)\n";
                continue;
            }
            if (t.bytes.empty()) {
                cerr << "Error: empty file " << name << " (skipped)\n";
                continue;
            }
            files[n].name = name;
            files[n].code = new Document(t);
            ids.put(name, n++);
        }
        if (!n) throw std::runtime_error("no readable files in " + dir.u8string());
    }
    Index lookup(const string& name, const string& dir) const {
        Index i;
        if (!ids.find(name, i))
            throw std::runtime_error("file " + name + " not found in " + dir + " among readable non-empty files");
        return i;
    }
    const string& name(Index i) const { return files[i].name; }
};

void analyze(const Corpus& c, const Graph& g) {
    cout << "Loaded " << c.n << (c.n == 1 ? " file:" : " files:");
    for (Index i = 0; i < c.n; ++i) cout << ' ' << c.name(i);
    cout << "\n\n[1] Similarity (K = " << K << ")\n";
    MaxHeap ranking(c.n*(c.n-1)/2);
    if (c.n == 1) cout << "No pairs\n";
    for (Index i = 0; i < c.n; ++i) {
        for (Index j = i+1; j < c.n; ++j) {
            LineScores scores = compareLines(*c.files[i].code, *c.files[j].code);
            double jac = g.weight(i,j);
            ranking.insert({i,j,jac});
            cout << c.name(i) << " - " << c.name(j) << "  Jaccard = " << jac*100
                 << "%  LCS = " << scores.lcs*100 << "%  Edit = " << scores.edit*100 << "%\n";
        }
    }
    cout << "\n[2] Ranking (by Jaccard)\n";
    Index rank = 0;
    if (ranking.empty()) cout << "No pairs\n";
    while (!ranking.empty()) {
        PairScore p = ranking.extractMax();
        cout << ++rank << ". " << c.name(p.a) << " - " << c.name(p.b)
             << "  " << p.score*100 << "%\n";
    }
    cout << "\n[3] Groups (threshold = " << Threshold*100 << "%)\n";
    Array<Index> labels(c.n);
    Index groups = g.components(labels);
    for (Index id = 1; id <= groups; ++id) {
        cout << "Group " << id << ":";
        for (Index i = 0; i < c.n; ++i)
            if (labels[i] == id) cout << ' ' << c.name(i);
        cout << '\n';
    }
}

void route(const Corpus& c, const Graph& g, Index s, Index t, bool widest) {
    Array<Index> parent(c.n), reverse(c.n);
    double width = 0;
    if (widest) width = g.widest(s,t,parent);
    else if (!g.shortest(s,t,parent)) {
        cout << "No path between " << c.name(s) << " and " << c.name(t) << '\n';
        return;
    }
    Index length = 0;
    for (Index u = t; u != s; u = parent[u]) reverse[length++] = u;
    cout << c.name(s);
    Index weakA = s, weakB = s;
    for (Index i = length; i > 0; --i) {
        Index a = i == length ? s : reverse[i];
        Index b = reverse[i-1];
        cout << " -> " << c.name(b);
        if (weakA == weakB && g.weight(a,b) == width) {
            weakA = a;
            weakB = b;
        }
    }
    cout << " (" << length << (length == 1 ? " edge)\n" : " edges)\n");
    if (widest) {
        cout << "bottleneck = " << width*100 << "% (weakest edge: ";
        if (length) cout << c.name(weakA) << " - " << c.name(weakB);
        else cout << "none";
        cout << ")\n";
    }
}

int main(int argc, char** argv) {
    try {
        string cmd = argc > 1 ? argv[1] : "";
        if (cmd == "help" && argc == 2) { usage(); return 0; }
        if (!((cmd == "analyze" && argc == 3) ||
              ((cmd == "path" || cmd == "widest") && argc == 5))) {
            cerr << "Error: invalid command or arguments\n";
            usage();
            return 1;
        }
        fs::path dir = fs::u8path(argv[2]);
        if (!fs::is_directory(dir))
            throw std::runtime_error("directory " + string(argv[2]) + " not found or not a directory");
        Corpus c(dir, countFiles(dir));
        Index s = 0, t = 0;
        if (cmd != "analyze") {
            s = c.lookup(argv[3], argv[2]);
            t = c.lookup(argv[4], argv[2]);
        }
        Graph g(c.n);
        for (Index i = 0; i < c.n; ++i)
            for (Index j = i+1; j < c.n; ++j)
                g.connect(i,j,jaccard(*c.files[i].code, *c.files[j].code));
        cout << std::fixed << std::setprecision(2);
        if (cmd == "analyze") analyze(c,g);
        else route(c,g,s,t,cmd == "widest");
        return 0;
    } catch (const std::exception& e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
