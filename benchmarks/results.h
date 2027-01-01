#pragma once

#include <iostream>
#include <string>
#include <vector>

// What we learned about one game. Times of a single frame are in milliseconds.
struct Result {
    std::string game;
    double mean = 0;
    double median = 0;
    double p95 = 0;  // 95 of 100 frames are faster than this
    double p99 = 0;
    double totalSeconds = 0;
    double spread = 0;  // how much the means of the runs differ: standard deviation in %

    double framesPerSecond() const;
};

// Each run is a list with the time of every frame, in milliseconds.
Result summarize(const std::string& game, const std::vector<std::vector<double>>& runs);

// A simple text file with one line per game.
void writeResults(std::ostream& file, const std::vector<Result>& results);
std::vector<Result> readResults(std::istream& file);

void printResults(std::ostream& out, const std::vector<Result>& results);

// Shows how many times faster each game is now. Games that are only in one of the
// lists are left out.
void printComparison(std::ostream& out, const std::vector<Result>& before,
                     const std::vector<Result>& after);
