#include "../include/IgnoreRules.h"
#include "../include/Utils.h"

#include <sstream>

bool IgnoreRules::matched(const std::string& pattern, const std::string& filename) {
    std::size_t m = pattern.size(), n = filename.size();
    std::vector<std::vector<bool>> dp(m + 1, std::vector<bool>(n + 1, false));
    dp[m][n] = true;
    for(int i = static_cast<int>(m) - 1; i >= 0; i--) {
        for(int j = static_cast<int>(n); j >= 0; j--) {
            if(pattern[i] == '?') {
                dp[i][j] = j < n && dp[i + 1][j + 1]; 
            }
            else if(pattern[i] == '*') {
                dp[i][j] = dp[i + 1][j] || (j < n && dp[i][j + 1]);
            }
            else if(pattern[i] == '\\') {
                if(i + 1 < m) {
                    dp[i][j] = j < n && pattern[i + 1] == filename[j] && dp[i + 2][j + 1];
                }
                else {
                    dp[i][j] = j < n && pattern[i] == filename[j] && dp[i + 1][j + 1];
                }
            }
            else {
                dp[i][j] = j < n && pattern[i] == filename[j] && dp[i + 1][j + 1];
            }
        }
    }

    return dp[0][0];

}


void IgnoreRules::parse(const std::string& data) {
    rules.clear();

    std::istringstream input(data);
    std::string line;
    while(getline(input, line)) {
        if(!line.empty() && line.back() == '\r') line.pop_back();
        if(line.empty()) continue;
        if(line[0] == '#') continue;
        bool negated = false;
        if(line[0] == '!') {
            negated = true;
            line.erase(0, 1);
        }
        if(!line.empty() && line[0] == '/') line.erase(0,1);
        if(line.empty()) continue;
        rules.push_back({line, negated});
    }
}

bool IgnoreRules::isIgnored(const std::string& filename) const {
    bool flag = false; // not ignored
    for(auto& rule : rules) {
        if(matched(rule.pattern, filename)) {
            if(rule.negated) flag = false;
            else flag = true;
        }
    } 
    return flag;
}
