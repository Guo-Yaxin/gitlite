#include "../include/Index.h"
#include <sstream>

bool Index::hasAddition(const std::string& filename) const {
    if(additions.find(filename) != additions.end()) return true;
    return false;
}

void Index::stageAddition(const std::string& filename, const std::string& blob_id) {
    removals.erase(filename);
    additions[filename] = blob_id;
}

void Index::stageRemoval(const std::string& filename) {
    additions.erase(filename);
    removals.insert(filename);
}


//clear temporary records, don't delete file
void Index::unstageFile(const std::string& filename) { 
    additions.erase(filename);
    removals.erase(filename);
}

std::string Index::serialize() const {
    std::string result = std::to_string(additions.size()) + '\n';
    for(const auto& a : additions) {
        result += std::to_string(a.first.size()) + '\n' + a.first + '\n' + a.second + '\n';
    }
    
    result += std::to_string(removals.size()) + '\n';
    for(const auto& f : removals) {
        result += std::to_string(f.size()) + '\n' + f + '\n';
    }
    
    return result;
}

Index Index::deserialize(const std::string& data) {
    std::istringstream input(data);
    std::string line;

    Index result;

    std::getline(input, line);
    std::size_t add_count = std::stoull(line);
    for(std::size_t i = 0; i < add_count; i++) {
        std::getline(input, line);
        std::size_t n_length = std::stoull(line);
        std::string filename(n_length, '\0');
        input.read(filename.data(), static_cast<std::streamsize>(n_length));
        input.get(); // get last '\n'
        std::getline(input, line);
        std::string file_id = line;
        result.additions.insert({filename, file_id});
    }

    std::getline(input, line);
    std::size_t rem_count = std::stoull(line);
    for(std::size_t i = 0; i < rem_count; i++) {
        std::getline(input, line);
        std::size_t n_length = std::stoull(line);
        std::string filename(n_length, '\0');
        input.read(filename.data(), static_cast<std::streamsize>(n_length));
        input.get(); // get last '\n'
        result.removals.insert(filename);
    }

    return result;
}

std::map<std::string, std::string> Index::getAdditions() const {
    return additions;
}

std::set<std::string> Index::getRemovals() const {
    return removals;
}

void Index::clear() {
    additions.clear();
    removals.clear();
}

bool Index::empty() const {
    if(additions.empty() && removals.empty()) return true;
    return false;
}