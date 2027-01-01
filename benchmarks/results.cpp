#include "benchmarks/results.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace {

double sum(const std::vector<double>& values) {
    return std::accumulate(values.begin(), values.end(), 0.0);
}

double average(const std::vector<double>& values) { return sum(values) / values.size(); }

// `sorted` must be in order. `part` is between 0 and 1.
double percentile(const std::vector<double>& sorted, double part) {
    size_t index = static_cast<size_t>(part * sorted.size());
    return sorted[std::min(index, sorted.size() - 1)];
}

template <typename... Values>
std::string format(const char* pattern, Values... values) {
    char text[200];
    std::snprintf(text, sizeof(text), pattern, values...);
    return text;
}

}  // namespace

double Result::framesPerSecond() const { return 1000 / mean; }

Result summarize(const std::string& game, const std::vector<std::vector<double>>& runs) {
    std::vector<double> all;
    std::vector<double> means;
    for (const std::vector<double>& run : runs) {
        all.insert(all.end(), run.begin(), run.end());
        means.push_back(average(run));
    }
    std::sort(all.begin(), all.end());

    Result result;
    result.game = game;
    result.mean = average(all);
    result.median = percentile(all, 0.5);
    result.p95 = percentile(all, 0.95);
    result.p99 = percentile(all, 0.99);
    result.totalSeconds = sum(all) / 1000;

    double squares = 0;
    for (double mean : means) {
        squares += (mean - average(means)) * (mean - average(means));
    }
    result.spread = 100 * std::sqrt(squares / means.size()) / average(means);
    return result;
}

void writeResults(std::ostream& file, const std::vector<Result>& results) {
    file << "game mean_ms median_ms p95_ms p99_ms total_s spread_percent\n";
    for (const Result& r : results) {
        file << r.game << " " << r.mean << " " << r.median << " " << r.p95 << " " << r.p99 << " "
             << r.totalSeconds << " " << r.spread << "\n";
    }
}

std::vector<Result> readResults(std::istream& file) {
    std::vector<Result> results;
    std::string line;
    std::getline(file, line);  // the names of the columns
    while (std::getline(file, line)) {
        std::istringstream words(line);
        Result r;
        if (!(words >> r.game >> r.mean >> r.median >> r.p95 >> r.p99 >> r.totalSeconds >>
              r.spread)) {
            throw std::runtime_error("cannot understand this result: " + line);
        }
        results.push_back(r);
    }
    return results;
}

void printResults(std::ostream& out, const std::vector<Result>& results) {
    out << format("%-14s %9s %9s %9s %9s %9s %9s %8s\n", "game", "mean ms", "median", "p95", "p99",
                  "FPS", "total s", "spread");
    for (const Result& r : results) {
        out << format("%-14s %9.4f %9.4f %9.4f %9.4f %9.0f %9.2f %7.2f%%\n", r.game.c_str(), r.mean,
                      r.median, r.p95, r.p99, r.framesPerSecond(), r.totalSeconds, r.spread);
    }
}

void printComparison(std::ostream& out, const std::vector<Result>& before,
                     const std::vector<Result>& after) {
    out << format("%-14s %12s %12s %9s %9s\n", "game", "before ms", "after ms", "faster", "p99");
    double logarithms = 0;
    int games = 0;
    for (const Result& now : after) {
        for (const Result& then : before) {
            if (then.game != now.game) {
                continue;
            }
            out << format("%-14s %12.4f %12.4f %8.2fx %8.2fx\n", now.game.c_str(), then.mean,
                          now.mean, then.mean / now.mean, then.p99 / now.p99);
            logarithms += std::log(then.mean / now.mean);
            games++;
        }
    }
    if (games > 0) {
        // The geometric mean is the fair average of "times faster".
        out << format("%-14s %12s %12s %8.2fx\n", "average", "", "", std::exp(logarithms / games));
    }
}
