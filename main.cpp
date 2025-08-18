#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
#include <cstring>
#include <map>

#include "model.hpp"
#include "util.hpp"
#include "strategies.hpp"
#include <chrono>

using namespace std;
using namespace std::chrono;

void usage() {
    cout << "Usage: ./main " << endl;
    cout << "    --input <file> " << endl;
    cout << "    --strategy <single|majority|self_consistency> " << endl;
    cout << "    --samples <N> " << endl;
    cout << "    --seed <uint> " << endl;
    cout << "    --max-chars <int> " << endl;
    cout << "    --timeout-ms <int>" << endl;
    exit(1);
}

class Summarizer {
public:
    Summarizer(unique_ptr<Model> model, unique_ptr<FeedbackStrategy> strategy, int samples, unsigned int seed, int max_chars, int timeout_ms) {
        this->model = move(model);
        this->strategy = move(strategy);
        this->samples = samples;
        this->seed = seed;
        this->max_chars = max_chars;
        this->timeout_ms = timeout_ms;
    }
    void summarize(const std::string& input) {
        auto start = std::chrono::high_resolution_clock::now();

        vector<pair<string, bool>> llm_responses;
        for (int i = 0; i < samples; i++) {
            llm_responses.push_back(model->summarize(input, max_chars, seed + i));
        }

        vector<string> summaries;
        for (const auto& response : llm_responses) {
            summaries.push_back(response.first);
        }
        const SummarizerResults summary = strategy->summarize(summaries);

        for (const auto& response : llm_responses) {
            if (response.first == summary.summary) {
                is_truncated = response.second;
            }
        }
        final_summary = summary.summary;
        unique_candidates = summary.unique_candidates;
        top_candidate_votes = summary.top_candidate_votes;
        agreement_rate = (float)top_candidate_votes / (float)samples;
        auto end = std::chrono::high_resolution_clock::now();
        latency_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    }
    bool isTruncated() {
        return is_truncated;
    }
    string getFinalSummary() {
        return final_summary;
    }
    int getUniqueCandidates() {
        return unique_candidates;
    }
    int getTopCandidateVotes() {
        return top_candidate_votes;
    }
    float agreementRate() {
        return agreement_rate;
    }
    string resultsToJson(){
        std::stringstream ss;
        ss << "{";
        ss << "\"final_summary\": \"" << final_summary << "\"";
        ss << ", \"strategy_used\": \"" << strategy->getName() << "\"";
        ss << ", \"num_samples\": " << samples;
        ss << ", \"agreement_rate\": " << agreement_rate;
        ss << ", \"latency_ms\": " << latency_ms;
        ss << ", \"diagnostics\": ";
        ss << " {";
        ss << "\"unique_candidates\": " << unique_candidates;
        ss << ", \"top_candidate_votes\": " << top_candidate_votes;
        ss << ", \"truncated\": " << is_truncated;
        ss << "}";
        ss << "}";
        return ss.str();
    }
private:
    unique_ptr<Model> model;
    unique_ptr<FeedbackStrategy> strategy;
    int samples;
    unsigned int seed;
    int max_chars;
    int timeout_ms;
    int latency_ms;
    bool is_truncated;
    float agreement_rate;
    string final_summary;
    int unique_candidates;
    int top_candidate_votes;
    };
int main(int argc, char** argv) {
    string input_file;
    string strategy = "majority";
    int samples = 1;
    unsigned int seed = 0;
    int max_chars = 100;
    int timeout_ms = 1000;
    string input;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--input") == 0) {
            input_file = argv[i + 1];
        } else if (strcmp(argv[i], "--strategy") == 0) {
            strategy = argv[i + 1];
        } else if (strcmp(argv[i], "--samples") == 0) {
            samples = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--seed") == 0) {
            seed = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--max-chars") == 0) {
            max_chars = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--timeout-ms") == 0) {
            timeout_ms = atoi(argv[i + 1]);
        } else {
            cerr << "Unknown option: " << argv[i] << endl;
            usage();
        }
        i++;
    }
    
    if (input_file.empty()) {
        cerr << "Missing input file" << endl;
        usage();
    }

    fstream fs(input_file, fstream::in);
    if (!fs.is_open()) {
        throw std::runtime_error("Failed to open file");
    }
    string line;
    while (getline(fs, line)) {
        input += line;
    }
    fs.close();

    Summarizer summarizer(unique_ptr<Model>(new MockModel()), StrategyFactory::createStrategy(strategy), samples, seed, max_chars, timeout_ms);
    summarizer.summarize(input);
    cout<<summarizer.resultsToJson()<<endl;
    return 0;
}