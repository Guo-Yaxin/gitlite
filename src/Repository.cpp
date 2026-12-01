#include "../include/Repository.h"
#include "../include/Utils.h"
#include <filesystem>
#include <queue>
#include <stdexcept>
#include <sstream>

// main.cpp 的 checkCWD 依赖此方法，请保留。
std::string Repository::getGitliteDir() {
    return ".gitlite";
}

std::string Repository::getObjPath(const std::string& category, const std::string& id) {
    std::string path = Utils::join(getGitliteDir(), "objects", category);
    return Utils::join(path, id.substr(0, 2), id.substr(2));
}


std::string Repository::saveCommit(const Commit& commit) {
    std::string id = commit.getId();
    std::string filename = getObjPath("commits", id);
    Utils::writeContents(filename, commit.serialize());
    return id;
}

std::string Repository::saveBlob(const std::string& content) {
    std::string blob_id = Utils::sha1(content);
    std::string filename = getObjPath("blobs", blob_id);
    Utils::writeContents(filename, content);
    return blob_id;
}

void Repository::saveIndex(const Index& index) {
    std::string path = Utils::join(getGitliteDir(), "index");
    Utils::writeContents(path, index.serialize());
}

void Repository::createBranches(const std::string& branch_name, const std::string& commit_id) { 
    std::string headsDir = Utils::join(getGitliteDir(), "refs", "heads");
    std::string path = Utils::join(headsDir, branch_name);
    auto remotes = loadRemotes();
    if (Utils::exists(path) || remotes.find(branch_name) != remotes.end()) {
        Utils::exitWithMessage("A branch with that name already exists.");
    }
    Utils::writeContents(path, commit_id + '\n');
} 

Commit Repository::loadCommit(const std::string& id) {
    std::string path = getObjPath("commits", id);
    std::string data = Utils::readContentsAsString(path);
    return Commit::deserialize(data);
    
}

Index Repository::loadIndex() {
    std::string path = Utils::join(getGitliteDir(), "index");
    std::string data = Utils::readContentsAsString(path);
    return Index::deserialize(data);
}

IgnoreRules Repository::loadIgnoreRules() {
    if(!Utils::isFile(".gitliteignore")) return IgnoreRules();
    std::string data = Utils::readContentsAsString(".gitliteignore");
    IgnoreRules ignore_rules;
    ignore_rules.parse(data);
    return ignore_rules;
}

std::string Repository::getHeadCommitId() {
    std::string head_path = Utils::join(getGitliteDir(), "HEAD");
    std::string head_data = Utils::readContentsAsString(head_path);
    if(!head_data.empty() && head_data.back() == '\n') {
        head_data.pop_back();
    }
    std::string branch_path = Utils::join(Repository::getGitliteDir(), head_data);
    std::string head_commit_id = Utils::readContentsAsString(branch_path);
    if (!head_commit_id.empty() && head_commit_id.back() == '\n') {
        head_commit_id.pop_back();
    }
    return head_commit_id; 
}

void Repository::createTag(const std::string& tag_name, const std::string& commit_id) {
    std::string path = Utils::join(getGitliteDir(), "refs", "tags");
    std::vector<std::string> filesname = Utils::plainFilenamesIn(path);
    for(auto& name : filesname) {
        if(name == tag_name) {
            Utils::exitWithMessage("A tag with that name already exists.");
        }
    }
    std::string tag_path = Utils::join(path, tag_name);
    Utils::writeContents(tag_path, commit_id + '\n');
}

std::map<std::string, std::string> Repository::getTag() {
    std::map<std::string, std::string> tags;
    std::string tags_dir = Utils::join(getGitliteDir(), "refs", "tags");
    std::vector<std::string> names = Utils::plainFilenamesIn(tags_dir);
    for (const auto& name : names) {
        std::string tag_path = Utils::join(tags_dir, name);
        std::string commit_id = Utils::readContentsAsString(tag_path);
  
        if (!commit_id.empty() && commit_id.back() == '\n') {
            commit_id.pop_back();
        }

        tags[name] = commit_id;
    }

    return tags;

}

std::vector<std::string> Repository::getCommitIds() {
    std::vector<std::string> ids;
    std::string commits_dir = Utils::join(getGitliteDir(), "objects", "commits");
    if(!Utils::isDirectory(commits_dir)) {
        return ids;
    }
    for(auto& entry : std::filesystem::directory_iterator(commits_dir)) {
        if(!entry.is_directory()) continue;
        std::string prefix = entry.path().filename().string();
        std::vector<std::string> suffixes = Utils::plainFilenamesIn(entry.path().string());
        for(auto& suffix : suffixes) {
            ids.push_back(prefix + suffix);
        }
    }

    return ids;

}

std::string Repository::resolveRevision(const std::string& revision) {
    //1.is the same tag_name
    auto tags = Repository::getTag();
    auto it = tags.find(revision);
    if(it != tags.end()) return it->second;

    //2.is commit_id with the same prefix
    std::string best;

    if(!revision.empty()) {
        auto ids = Repository::getCommitIds();

        for(auto& id : ids) {
            if(id.compare(0, revision.size(), revision) == 0) {
                if(best.empty() || id < best) {
                    best = id;
                }
            }
        }
    }

    //3.not matchint commit found
    if(best.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    return best;
    
}

std::vector<std::string> Repository::getRefCommitIds() {
    std::vector<std::string> ids;
    std::string refs_dir = Utils::join(getGitliteDir(), "refs");
    if(!Utils::isDirectory(refs_dir)) return ids;
    for(auto& entry : std::filesystem::recursive_directory_iterator(refs_dir)) {
        if(!entry.is_regular_file()) continue;
        std::string id = Utils::readContentsAsString(entry.path().string());
        if(!id.empty() && id.back() == '\n') id.pop_back();
        ids.push_back(id);
    }

    return ids;

}

std::string Repository::loadBlob(const std::string& id) {
    std::string path = getObjPath("blobs", id);
    return Utils::readContentsAsString(path);
}

void Repository::restoreWorkingTree(const Commit& current, const Commit& target, const Index& index) {
    //Check out the complete snapshot of the given branch’s head commit.
    IgnoreRules ignore_rules = Repository::loadIgnoreRules();
    std::map<std::string, std::string> target_files = target.getFiles();
    for (const auto& entry : target_files) {
        const std::string& filename = entry.first;
        if (Utils::isFile(filename) && !current.hasFile(filename) && !index.hasAddition(filename)
            && !ignore_rules.isIgnored(filename)) {
            Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
        }
    }

    auto current_files = current.getFiles();
    for (const auto& entry : current_files) {
        const std::string& filename = entry.first;
        if (!target.hasFile(filename) && Utils::isFile(filename)) {
            Utils::restrictedDelete(filename);
        }
    }

    for (const auto& entry : target_files) {
        const std::string& filename = entry.first;
        const std::string& blob_id = entry.second;
        std::string content = Repository::loadBlob(blob_id);
        Utils::writeContents(filename, content);
    }
}

std::set<std::string> Repository::getAncestors(const std::string& id) {
    std::set<std::string> ancestors;
    std::vector<std::string> pending = {id};

    while (!pending.empty()) {
        std::string current_id = pending.back();
        pending.pop_back();

        if (ancestors.find(current_id) != ancestors.end()) {
            continue;
        }

        ancestors.insert(current_id);

        Commit current = loadCommit(current_id);

        for (const auto& parent_id : current.getParent()) {
            pending.push_back(parent_id);
        }
    }

    return ancestors;
}

std::string Repository::findSplitPoint(const std::string& current_id, const std::string& given_id) {
    auto ancestors = getAncestors(current_id);

    std::queue<std::string> pending;
    std::set<std::string> visited;

    pending.push(given_id);

    while (!pending.empty()) {
        std::string id = pending.front();
        pending.pop();
        if (visited.find(id) != visited.end()) {
            continue;
        }
        visited.insert(id);
        if (ancestors.find(id) != ancestors.end()) {
            return id;
        }
        Commit commit = loadCommit(id);
        for (const auto& parent_id : commit.getParent()) {
            pending.push(parent_id);
        }
    }
    throw std::logic_error("No common ancestor found.");
}

void Repository::saveRemotes(const std::map<std::string, std::string>& remotes) {

    std::string data = std::to_string(remotes.size()) + '\n';

    for (const auto& entry : remotes) {
        const std::string& name = entry.first;
        const std::string& path = entry.second;

        data += name + '\n';
        data += std::to_string(path.size()) + '\n';
        data += path;
        data += '\n';
    }

    std::string config_path = Utils::join(getGitliteDir(), "config");
    Utils::writeContents(config_path, data);
}

std::map<std::string, std::string> Repository::loadRemotes() {
    std::map<std::string, std::string> remotes;
    std::string config_path = Utils::join(getGitliteDir(), "config");
    if (!Utils::isFile(config_path)) {
        return remotes;
    }
    std::string data = Utils::readContentsAsString(config_path);
    std::istringstream input(data);

    std::string line;
    std::getline(input, line);
    std::size_t count = std::stoull(line);
    for (std::size_t i = 0; i < count; ++i) {
        std::string name;
        std::getline(input, name);

        std::getline(input, line);
        std::size_t path_length = std::stoull(line);

        std::string path(path_length, '\0');
        input.read(path.data(), static_cast<std::streamsize>(path_length));
        input.get();

        remotes[name] = path;
    }

    return remotes;

}

std::map<std::string, std::string> Repository::getBranchRefs() {
    std::map<std::string, std::string> refs;
    std::string heads_dir = Utils::join(getGitliteDir(), "refs", "heads");
    for (const auto& name : Utils::plainFilenamesIn(heads_dir)) {
        refs[name] = Utils::join("refs", "heads", name);
    }
    std::string remotes_dir = Utils::join(getGitliteDir(), "refs", "remotes");
    if (Utils::isDirectory(remotes_dir)) {
        for (const auto& entry : std::filesystem::directory_iterator(remotes_dir)) {
            if (!entry.is_directory()) {
                continue;
            }
            std::string remote_name = entry.path().filename().string();
            auto names = Utils::plainFilenamesIn(entry.path().string());
            for (const auto& branch_name : names) {
                std::string name = remote_name + "/" + branch_name;
                refs[name] = Utils::join("refs", "remotes", name);
            }
        }
    }
    return refs;
}

void Repository::copyObjects(const std::string& source_dir, const std::string& target_dir) {
    std::vector<std::string> categories = {"commits", "blobs"};
    for (const auto& category : categories) {
        std::string source_objects = Utils::join(source_dir, "objects", category);
        std::string target_objects = Utils::join(target_dir, "objects", category);
        if (!Utils::isDirectory(source_objects)) {
            continue;
        }

        for (const auto& entry : std::filesystem::recursive_directory_iterator(source_objects)) {
            if (!entry.is_regular_file()) {
                continue;
            }
            std::string relative_path = entry.path().lexically_relative(source_objects).string();
            std::string target_path = Utils::join(target_objects, relative_path);
            if (Utils::exists(target_path)) {
                continue;
            }
            std::string content = Utils::readContentsAsString(entry.path().string());
            Utils::writeContents(target_path, content);
        }
    }
}