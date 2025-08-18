#if !defined(STRATEGIES_H)
#define STRATEGIES_H

#include "util.hpp"

class FeedbackStrategy {
public:
    virtual string summarize(const std::vector<string>& summaries) = 0;
};


class MajorityStrategy : public FeedbackStrategy {
public:
    string summarize(const std::vector<string>& summaries) override {
        std::map<string, std::vector<string>> counts;
        for (const auto& summary : summaries) {
            counts[normalizer.normalize(summary)].push_back(summary);
        }
        int max_count = 0;
        string result;
        for (const auto& pair : counts) {
            if (pair.second.size() > max_count) {
                max_count = pair.second.size();
                result = pair.first;
            }
        }
        return counts[result][0]; // return the first summary
    }
private:
    FeedbackNormalizer normalizer;
};

class SelfConsistencyStrategy : public FeedbackStrategy {
public:
    string summarize(const std::vector<string>& summaries) override {
        return summaries[0];
    }
};

class SingleStrategy : public FeedbackStrategy {
public:
    string summarize(const std::vector<string>& summaries) override {
        return summaries[0];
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