#include <fstream>
#include <iostream>
#include <memory>
#include <vector>
#include <cstring>
#include <map>

#include "model.hpp"
#include "util.hpp"
#include "strategies.hpp"

using namespace std;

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
    string summarize(const std::string& input) {
        vector<string> summaries;
        for (int i = 0; i < samples; i++) {
            summaries.push_back(model->summarize(input, max_chars, seed));
        }
        return strategy->summarize(summaries);
    }
private:
    unique_ptr<Model> model;
    unique_ptr<FeedbackStrategy> strategy;
    int samples;
    unsigned int seed;
    int max_chars;
    int timeout_ms;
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
    time_t start = time(nullptr);
    string summary = summarizer.summarize(input);
    time_t end = time(nullptr);

    map<string, string> fields;
    fields["summary"] = summary;
    fields["time"] = to_string(end - start);
    cout << ToJson(fields) << endl;
    return 0;
}