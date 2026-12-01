#include "../include/Commit.h"
#include "../include/Utils.h"
#include <sstream>


// 建议类 Commit 的实现文件，可按需使用或删除。
std::string Commit::serialize() const {
    std::string result = std::to_string(time) + '\n';

    result += std::to_string(msg.size()) + '\n' + msg + '\n';
    
    result += std::to_string(parent.size()) + '\n';
    for(const auto& p : parent) {
        result += p + '\n';
    }
    
    result += std::to_string(files.size()) + '\n';
    for(const auto& f : files) {
        result += std::to_string(f.first.size()) + '\n' + f.first + '\n' + f.second + '\n';
    }
    
    return result;
}

std::string Commit::getId() const {
    std::string data = serialize();
    return Utils::sha1(data);
}

Commit Commit::deserialize(const std::string& data) {
    std::istringstream input(data);
    std::string line;

    std::getline(input, line);
    std::time_t timestamp = std::stoll(line);

    std::getline(input, line);
    std::size_t message_length = std::stoull(line);
    std::string message(message_length, '\0');
    input.read(message.data(), static_cast<std::streamsize>(message_length));
    input.get(); // get last '\n'

    Commit result(timestamp, message, {});

    std::getline(input, line);
    std::size_t p_count = std::stoull(line);
    for(std::size_t i = 0; i < p_count; i++) {
        std::getline(input, line);
        result.parent.push_back(line);
    }

    std::getline(input, line);
    std::size_t f_count = std::stoull(line);
    for(std::size_t i = 0; i < f_count; i++) {
        std::getline(input, line);
        std::size_t n_length = std::stoull(line);
        std::string filename(n_length, '\0');
        input.read(filename.data(), static_cast<std::streamsize>(n_length));
        input.get(); // get last '\n'
        std::getline(input, line);
        std::string file_id = line;
        result.files.insert({filename, file_id});
    }

    return result;
}

bool Commit::hasFile(const std::string& filename) const {
    if(files.find(filename) != files.end()) return true;
    return false;
}

std::string Commit::getBlobId(const std::string& filename) const {
    return files.at(filename);
}

std::map<std::string, std::string> Commit::getFiles() const {
    return files;
}

std::string Commit::formatLog() const {
    char date[64];
    std::strftime(date, sizeof(date), "%a %b %d %H:%M:%S %Y %z", std::localtime(&time));
    std::string result = "===\n";
    result += "commit " + getId() + '\n';
    if(parent.size() > 1) {
        result += "Merge: " + parent[0].substr(0, 7) + ' ' + parent[1].substr(0, 7) + '\n';
    }
    result += "Date: " + std::string(date) +'\n';
    result += msg + '\n';
    result += '\n';

    return result;
}

std::vector<std::string> Commit::getParent() const {
    return parent;
}

std::time_t Commit::getTime() const {
    return time;
}

