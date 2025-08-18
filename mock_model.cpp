#include "model.hpp"
#include <vector>
#include <string>
#include <sstream>
#include <random>
#include <algorithm>
#include <thread>
pair<string, bool> MockModel::summarize(const std::string& input, const int max_chars, const unsigned int seed) {
    std::mt19937 gen(seed);
    std::vector<string> targets = {
        "faster deployments",
        "fewer failed deploys",
        "clearer rollback signals",
        "safer rollbacks"
    };
    std::vector<string> bottlenecks = {
        "flaky tests",
        "slow container pulls",
        "large images",
        "hardware limits"
    };
    vector<int> idxs = getTwoIndexes(targets.size()-1, seed);
    
    // Simulate LLM response time
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    stringstream ss;
    ss << "Users want " << targets[idxs[0]] << " and " << targets[idxs[1]] << ". " << "Current pipeline bottlenecks are " << bottlenecks[idxs[0]] << " and " << bottlenecks[idxs[1]] << ".";
    if (ss.str().length() > max_chars) {
        ss.str().resize(max_chars);
        return {ss.str(), true};
    }
    return {ss.str(), false};
}

vector<int> MockModel::getTwoIndexes(int max_idx, int seed) {
    std::mt19937 gen(seed);
    std::uniform_int_distribution<int> dis(0, max_idx - 1);
    int target_index = dis(gen);
    if (target_index == max_idx) {
        return {target_index, 0};
    } else {
        return {target_index, target_index + 1};
    }
}