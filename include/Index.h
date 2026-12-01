#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <map>
#include <set>

class Index{
private:
    std::map<std::string, std::string> additions;
    std::set<std::string> removals; 
public:
    bool hasAddition(const std::string& filename) const;
    void stageAddition(const std::string& filename, const std::string& blob_id);
    void stageRemoval(const std::string& filename);
    void unstageFile(const std::string& filename);
    std::string serialize() const; //details saved in strucutre.txt 
    static Index deserialize(const std::string& data);
    std::map<std::string, std::string> getAdditions() const;
    std::set<std::string> getRemovals() const;
    void clear();
    bool empty() const;

};

#endif // INDEX_H
