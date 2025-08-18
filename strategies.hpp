#if !defined(STRATEGIES_H)
#define STRATEGIES_H

#include "util.hpp"


struct SummarizerResults{
    string summary;
    size_t unique_candidates;
    size_t top_candidate_votes;
};

class FeedbackStrategy {
public:
    virtual SummarizerResults summarize(const std::vector<string>& summaries) = 0;
    virtual string getName() = 0;
};


class MajorityStrategy : public FeedbackStrategy {
public:
    SummarizerResults summarize(const std::vector<string>& summaries) override {
        std::map<string, std::vector<string>> counts;
        for (const auto& summary : summaries) {
            counts[normalizer.normalize(summary)].push_back(summary);
        }
        size_t max_count = 0;
        string result;
        for (const auto& pair : counts) {
            if (pair.second.size() > max_count) {
                max_count = pair.second.size();
                result = pair.second[0];
            }
        }
        return {result, counts.size(), max_count};
    }
    string getName() override {
        return "majority";
    }
private:
    FeedbackNormalizer normalizer;
};

class SelfConsistencyStrategy : public FeedbackStrategy {
public:
    SummarizerResults summarize(const std::vector<string>& summaries) override {
        return {summaries[0], 1, 1};
    }
    string getName() override {
        return "self_consistency";
    }
};

class SingleStrategy : public FeedbackStrategy {
public:
    SummarizerResults summarize(const std::vector<string>& summaries) override {
        return {summaries[0], 1, 1};
    }
    string getName() override {
        return "single";
    }
};

class StrategyFactory {
public:
    static unique_ptr<FeedbackStrategy> createStrategy(const string& strategy) {
        if (strategy == "single") {
            return unique_ptr<FeedbackStrategy>(new SingleStrategy());
        } else if (strategy == "majority") {
            return unique_ptr<FeedbackStrategy>(new MajorityStrategy());
        } else if (strategy == "self_consistency") {
            return unique_ptr<FeedbackStrategy>(new SelfConsistencyStrategy());
        } else {
            throw std::runtime_error("Invalid strategy");
        }
    }
};  
#endif