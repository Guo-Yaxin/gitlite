#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <ctime>
#include <map>
#include <vector>

// 建议类：抽象一次提交（消息、时间戳、父提交、文件快照），可自由设计或删除。
// tag 是指向提交的仓库引用，不属于 Commit 对象自身。
class Commit{
    std::time_t time;
    std::string msg;
    std::vector<std::string> parent;
    std::map<std::string, std::string> files;
    // std::string id;
public:
    Commit(std::time_t t, std::string m, std::vector<std::string> p, const std::map<std::string, std::string>& snapshot = {})
        : time(t), msg(m), parent(p), files(snapshot){}
    std::string serialize() const; //ex. "0\n14\ninitial commit\n0\n0\n"
    std::string getId() const;
    static Commit deserialize(const std::string& data);
    bool hasFile(const std::string& filename) const;
    std::string getBlobId(const std::string& filename) const;
    std::map<std::string, std::string> getFiles() const;
    std::string formatLog() const;
    std::vector<std::string> getParent() const;
    std::time_t getTime() const;
};

#endif // COMMIT_H
