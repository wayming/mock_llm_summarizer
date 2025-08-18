#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
#include <cstring>
#include <map>
#include <thread>
#include <mutex>
#include <atomic>
#include <memory>
#include <queue>
#include <chrono>
#include <condition_variable>

#include "model.hpp"
#include "util.hpp"
#include "strategies.hpp"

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

// class Task {
// public:
//     Task(string input, int samples, int max_chars, unsigned int seed) {
//         this->input = input;
//         this->samples = samples;
//         this->max_chars = max_chars;
//         this->seed = seed;
//     }
//     void doWork(unique_ptr<Model> model) {
//         auto result = model->summarize(this->input, this->max_chars, this->seed + this->samples);
//         {
//             lock_guard<mutex> lock(process_mutex);
//             responses.push_back(result);
//             cout << "Response: " << result.first << endl;
//         }
//         task_done.fetch_add(1, std::memory_order_relaxed);
//     }
        
    
// private:
//     string input;
//     int samples;
//     int max_chars;
//     unsigned int seed;
//     atomic<int> task_done;
// };

// class ThreadPool {
// public:
//     ThreadPool(int num_threads, shared_ptr<Model> model) : num_threads(num_threads) {
//         this->stop_flag = false;
//         this->responses_processed = 0;
//         this->samples = 0;
//         for (int i = 0; i < num_threads; i++) {
//             threads.emplace_back(thread(&ThreadPool::worker, this, model->clone()));
//         }
//     }
//     ~ThreadPool() {
//     }

//     void queue(string input, int samples, int max_chars, unsigned int seed) {
//         unique_lock<mutex> lock(tasks_mutex);
//         tasks.push(Task(input, samples, max_chars, seed));
//     }

//     void stop() {
//         this->stop_flag = true;
//     }

//     void join() {
//         for (auto& thread : threads) {
//             thread.join();
//         }
//     }
//     // Wait and get responses
//     vector<pair<string, bool>> getResponses() {
//         while (responses_processed < samples) {
//             std::this_thread::sleep_for(std::chrono::milliseconds(1000));
//         }
//         lock_guard<mutex> lock(responses_mutex);
//         vector<pair<string, bool>> result = responses;
//         responses.clear();
//         responses_processed = 0;
//         input.clear();
//         samples = 0;
//         max_chars = 0;
//         seed = 0;
//         return result;
//     }
// private:
//     void worker(unique_ptr<Model> model) {
//         while (!this->stop_flag) {
//             int task_idx = task_assgined.fetch_add(1, std::memory_order_relaxed);
//             if (task_idx >= samples) {
//                 break;
//             }
//             auto result = model->summarize(this->input, this->max_chars, this->seed + this->samples);
//             {
//                 lock_guard<mutex> lock(process_mutex);
//                 responses.push_back(result);
//                 cout << "Response: " << result.first << endl;
//             }
//             task_done.fetch_add(1, std::memory_order_relaxed);
//         }
//     }
//     int num_threads;
//     vector<thread> threads;
//     atomic<int> task_assgined;
//     atomic<int> task_done;
//     atomic<bool> stop_flag;

//     mutex responses_mutex;
//     vector<pair<string, bool>> responses;
    
//     mutex process_mutex;
//     condition_variable process_cv;
    
//     int samples;
//     unsigned int seed;
//     int max_chars;
//     string input;
// };

class Summarizer {
public:
    Summarizer(unique_ptr<Model> model, unique_ptr<FeedbackStrategy> strategy, int samples, int max_chars, unsigned int seed) {
        this->model = move(model);
        this->strategy = move(strategy);
        this->samples = samples;
        this->max_chars = max_chars;
        this->seed = seed;
    }

    void summarize(const std::string& input) {
        auto start = std::chrono::high_resolution_clock::now();

        atomic<int> task_assigned = 0;
        vector<pair<string, bool>> llm_responses;
        mutex process_mutex;

        // Worker thread
        auto worker = [&, this](unique_ptr<Model> model) {
            while (true) {
                int task_idx = task_assigned.fetch_add(1, std::memory_order_relaxed);
                if (task_idx >= this->samples) {
                    break;
                }
                auto result = model->summarize(input, this->max_chars, this->seed + task_idx);
                {
                    lock_guard<mutex> lock(process_mutex);
                    llm_responses.push_back(result);
                }
            }
        };
        vector<thread> threads;
        for (int i = 0; i < this->samples; i++) {
            threads.emplace_back(thread(worker, model->clone()));
        }
        for (auto& thread : threads) {
            thread.join();
        }

        // Summarize strategy
        vector<string> summaries;
        for (const auto& response : llm_responses) {
            summaries.push_back(response.first);
        }
        const SummarizerResults summary = strategy->summarize(summaries);

        // Get final summary
        for (const auto& response : llm_responses) {
            if (response.first == summary.summary) {
                is_truncated = response.second;
            }
        }
        final_summary = summary.summary;
        unique_candidates = summary.unique_candidates;
        top_candidate_votes = summary.top_candidate_votes;
        agreement_rate = (float)top_candidate_votes / (float)this->samples;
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
    int max_chars;
    unsigned int seed;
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

    Summarizer summarizer(
        unique_ptr<Model>(new MockModel()),
        StrategyFactory::createStrategy(strategy),
        samples,
        max_chars,
        seed);
    summarizer.summarize(input);
    cout<<summarizer.resultsToJson()<<endl;

    return 0;
}