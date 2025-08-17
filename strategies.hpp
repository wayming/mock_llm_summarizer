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
