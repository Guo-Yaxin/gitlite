#ifndef IGNORE_RULES_H
#define IGNORE_RULES_H

#include <string>
#include <vector>

class IgnoreRules{
private:
    struct Rule{
        std::string pattern;
        bool negated;
    };

    std::vector<Rule> rules;

    static bool matched(const std::string& pattern, const std::string& filename);

public:
    void parse(const std::string& data);
    bool isIgnored(const std::string& filename) const;
};

#endif // TGNORE_RULES_H