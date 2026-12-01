#include "../include/SomeObj.h"
#include "../include/Utils.h"
#include "../include/Repository.h"
#include "../include/IgnoreRules.h"

#include <ctime>
#include <set>
#include <queue>
#include <algorithm>
#include <filesystem>

SomeObj::SomeObj() {}

// ---------------- Subtask 1：init / add / commit / rm ----------------

void SomeObj::init() {
    // TODO: 创建 .gitlite 目录、initial commit 与 master 分支
    if(Utils::isDirectory(Repository::getGitliteDir())) {
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
    }
    Utils::createDirectories(Repository::getGitliteDir());
    Commit initial_commit(0, "initial commit", {});
    std::string initial_id = Repository::saveCommit(initial_commit);
    Repository::createBranches("master", initial_id);
    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    Utils::writeContents(head_path, "refs/heads/master\n");
    std::string index_path = Utils::join(Repository::getGitliteDir(), "index");
    Utils::writeContents(index_path, "0\n0\n");
}

void SomeObj::add(const std::string& filename) {
    // TODO: 将文件的当前内容加入暂存区
    if(!Utils::isFile(filename)) {
        Utils::exitWithMessage("File does not exist.");
    }

    std::string current_id = Repository::getHeadCommitId();
    Commit current = Repository::loadCommit(current_id);

    Index index = Repository::loadIndex();

    IgnoreRules ignore_rules = Repository::loadIgnoreRules();

    if(!current.hasFile(filename) && !index.hasAddition(filename) && ignore_rules.isIgnored(filename))
        return;

    std::string content = Utils::readContentsAsString(filename);
    std::string blob_id = Utils::sha1(content);
    if(current.hasFile(filename) && blob_id == current.getBlobId(filename)) {
        index.unstageFile(filename);
        Repository::saveIndex(index);
        return;
    }
    Repository::saveBlob(content);
    index.stageAddition(filename, blob_id);
    Repository::saveIndex(index);
    return;
}

void SomeObj::commit(const std::string& msg) {
    // TODO: 将暂存区保存为新提交，并推进当前分支
    if(msg.empty()) {
        Utils::exitWithMessage("Please enter a commit message.");
    }

    Index index = Repository::loadIndex();
    if(index.empty()) {
        Utils::exitWithMessage("No changes added to the commit.");
    }

    std::string current_id = Repository::getHeadCommitId();
    Commit current = Repository::loadCommit(current_id);
    auto new_files = current.getFiles();

    std::map<std::string, std::string> additions = index.getAdditions();
    for(auto& add : additions) {
        new_files[add.first] = add.second;
    }
    std::set<std::string> removals = index.getRemovals();
    for(auto&rem : removals) {
        new_files.erase(rem);
    }

    std::string p = current.getId();

    std::time_t timestamp = std::time(nullptr);

    Commit new_commit(timestamp, msg, {p}, new_files);
    std::string new_id = Repository::saveCommit(new_commit);

    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    std::string head_data = Utils::readContentsAsString(head_path);
    if(!head_data.empty() && head_data.back() == '\n') {
        head_data.pop_back();
    }
    std::string branch_path = Utils::join(Repository::getGitliteDir(), head_data);
    Utils::writeContents(branch_path, new_id + '\n');

    index.clear();
    Repository::saveIndex(index);
    
}

void SomeObj::rm(const std::string& filename) {
    // TODO: 将文件取消暂存，或标记为待删除
    std::string current_id = Repository::getHeadCommitId();
    Commit current = Repository::loadCommit(current_id);
    bool tracked = current.hasFile(filename);

    Index index = Repository::loadIndex();
    bool staged = index.hasAddition(filename);

    if(!staged && !tracked) {
        Utils::exitWithMessage("No reason to remove the file.");
    }

    if(staged && !tracked) {
        index.unstageFile(filename);
    }
    else {
        index.stageRemoval(filename);
        if(Utils::isFile(filename)) {
            Utils::restrictedDelete(filename);
        }
    }

    Repository::saveIndex(index);

}

// ---------------- Subtask 2：log / global-log / tag ----------------

void SomeObj::log() {
    // TODO: 从当前提交沿第一个父提交打印日志
    std::string cur_id = Repository::getHeadCommitId();
    while(true) {
        Commit current = Repository::loadCommit(cur_id);
        std::string result = current.formatLog();
        std::cout << result;
        std::vector<std::string> p = current.getParent();
        if(p.empty()) return;
        cur_id = p[0];
    }

}

void SomeObj::globalLog() {
    // TODO: 从所有本地分支、远程跟踪分支和标签出发，输出全部可达提交并按规范排序
    std::vector<std::string> pending = Repository::getRefCommitIds();
    std::set<std::string> visited;
    std::vector<Commit> commits;
    while(!pending.empty()) {
        std::string id = pending.back();
        pending.pop_back();
        if(visited.find(id) != visited.end()) continue;
        visited.insert(id);
        Commit current = Repository::loadCommit(id);
        commits.push_back(current);
        for(auto parent_id : current.getParent()) {
            pending.push_back(parent_id);
        }
    }

    std::sort(commits.begin(), commits.end(), [](const Commit& a, const Commit& b) {
        if(a.getTime() > b.getTime()) {
            return true;
        } 
        else if(a.getTime() < b.getTime()) {
            return false;
        }
        else {
            return a.getId() < b.getId();
        }
    });
    
    for(const auto& commit : commits) {
        std::cout << commit.formatLog();
    }
}

void SomeObj::listTags() {
    // TODO: 按字典序打印所有标签及其目标提交 id
    std::map<std::string, std::string> tags = Repository::getTag();
    for(const auto& tag : tags) {
        std::cout << tag.first << ' ' << tag.second << '\n';
    }
}

void SomeObj::tag(const std::string& name) {
    // TODO: 为当前提交创建轻量标签
    std::string commit_id = Repository::getHeadCommitId();
    Repository::createTag(name, commit_id);
}

void SomeObj::tag(const std::string& name, const std::string& revision) {
    // TODO: 为指定提交或标签所指提交创建轻量标签
    auto tags = Repository::getTag();
    if(tags.find(name) != tags.end()) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    std::string commit_id = Repository::resolveRevision(revision);
    Repository::createTag(name, commit_id);
}

// ---------------- Subtask 3：status / branch / rm-branch ----------------

void SomeObj::status() {
    // TODO: 显示分支、暂存区、未暂存修改与未跟踪文件
    auto branches = Repository::getBranchRefs();
    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    std::string head_ref = Utils::readContentsAsString(head_path);
    if (!head_ref.empty() && head_ref.back() == '\n') head_ref.pop_back();
    std::cout << "=== Branches ===\n";
    for (const auto& entry : branches) {
        const std::string& name = entry.first;
        const std::string& branch_ref = entry.second;
        if (branch_ref == head_ref) {
            std::cout << '*';
        }
        std::cout << name << '\n';
    }

    Index index = Repository::loadIndex();
    auto additions = index.getAdditions();
    auto removals = index.getRemovals();
    std::cout << "\n=== Staged Files ===\n";
    for (const auto& entry : additions) {
        std::cout << entry.first << '\n';
    }
    std::cout << "\n=== Removed Files ===\n";
    for (const auto& name : removals) {
        std::cout << name << '\n';
    }

    Commit current = Repository::loadCommit(Repository::getHeadCommitId());
    std::map<std::string, std::string> expected = current.getFiles();
    for (const auto& entry : additions) {
        expected[entry.first] = entry.second;
    }
    for (const auto& name : removals) {
        expected.erase(name);
    }
    std::cout << "\n=== Modifications Not Staged For Commit ===\n";
    for (const auto& entry : expected) {
        const std::string& name = entry.first;
        const std::string& expected_id = entry.second;

        if (!Utils::isFile(name)) {
            std::cout << name << " (deleted)\n";
            continue;
        }

        std::string content = Utils::readContentsAsString(name);
        std::string actual_id = Utils::sha1(content);
        if (actual_id != expected_id) {
            std::cout << name << " (modified)\n";
        }
    }

    std::vector<std::string> work_files = Utils::plainFilenamesIn(".");
    IgnoreRules ignore_rules = Repository::loadIgnoreRules();
    std::cout << "\n=== Untracked Files ===\n";
    for (const auto& name : work_files) {
        if (additions.find(name) != additions.end()) {
            continue;
        }

        bool tracked = current.hasFile(name);
        bool staged_removal = removals.find(name) != removals.end();
        if (tracked && !staged_removal) {
            continue;
        }

        if (!tracked && ignore_rules.isIgnored(name)) {
            continue;
        }

        std::cout << name << '\n';
    }    
}

void SomeObj::branch(const std::string& name) {
    // TODO: 新建指向当前提交的分支，不切换
    std::string commit_id = Repository::getHeadCommitId();
    Repository::createBranches(name, commit_id);
}

void SomeObj::rmBranch(const std::string& name) {
    // TODO: 删除分支指针，不删除其提交
    std::string branch = Utils::join("refs", "heads", name);
    std::string path = Utils::join(Repository::getGitliteDir(), branch);
    if(!Utils::isFile(path)) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }   
    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    std::string cur_branch = Utils::readContentsAsString(head_path);
    if(!cur_branch.empty() && cur_branch.back() == '\n') cur_branch.pop_back();
    if(cur_branch == branch) {
        Utils::exitWithMessage("Cannot remove the current branch.");
    }
    std::filesystem::remove(path);
    
}

// ---------------- Subtask 4：checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string& name) {
    // TODO: 切换到指定分支
    auto branches = Repository::getBranchRefs();
    auto it = branches.find(name);
    if (it == branches.end()) {
        Utils::exitWithMessage("No such branch exists.");
    }
    std::string target_ref = it->second;

    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    std::string current_ref = Utils::readContentsAsString(head_path);
    if (!current_ref.empty() && current_ref.back() == '\n') {
        current_ref.pop_back();
    }
    if (current_ref == target_ref) {
        Utils::exitWithMessage("No need to checkout the current branch.");
    }

    Commit current = Repository::loadCommit(Repository::getHeadCommitId());
    std::string target_path = Utils::join(Repository::getGitliteDir(), target_ref);
    std::string target_id = Utils::readContentsAsString(target_path);
    if (!target_id.empty() && target_id.back() == '\n') {
        target_id.pop_back();
    }
    Commit target = Repository::loadCommit(target_id);
    Index index = Repository::loadIndex();
    Repository::restoreWorkingTree(current, target, index);

    Utils::writeContents(head_path, target_ref + '\n');

    index.clear();
    Repository::saveIndex(index);
}

void SomeObj::checkoutFile(const std::string& filename) {
    // TODO: 用当前提交中的版本覆盖工作目录中的文件
    std::string commit_id = Repository::getHeadCommitId();
    Commit current = Repository::loadCommit(commit_id);
    if (!current.hasFile(filename)) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    std::string blob_id = current.getBlobId(filename);
    std::string content = Repository::loadBlob(blob_id);
    Utils::writeContents(filename, content);
}

void SomeObj::checkoutFileInCommit(const std::string& revision, const std::string& filename) {
    // TODO: 用指定 revision 的版本覆盖工作文件，支持标签与 id 缩写
    std::string commit_id = Repository::resolveRevision(revision);
    Commit target = Repository::loadCommit(commit_id);
    if (!target.hasFile(filename)) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }
    std::string blob_id = target.getBlobId(filename);
    std::string content = Repository::loadBlob(blob_id);
    Utils::writeContents(filename, content);
}

void SomeObj::reset(const std::string& revision) {
    // TODO: 解析 revision，检出指定提交并移动当前分支头
    std::string target_id = Repository::resolveRevision(revision);
    Commit target = Repository::loadCommit(target_id);
    Commit current = Repository::loadCommit(Repository::getHeadCommitId());
    Index index = Repository::loadIndex();

    Repository::restoreWorkingTree(current, target, index);

    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    std::string current_ref = Utils::readContentsAsString(head_path);
    if (!current_ref.empty() && current_ref.back() == '\n') {
        current_ref.pop_back();
    }
    std::string branch_path = Utils::join(Repository::getGitliteDir(), current_ref);
    
    Utils::writeContents(branch_path, target_id + '\n');

    index.clear();
    Repository::saveIndex(index);
}

// ---------------- Subtask 5：merge ----------------

void SomeObj::merge(const std::string& name) {
    // TODO: 将指定分支合并到当前分支
    // 1. Validate inputs and read branch references
    Index index = Repository::loadIndex();
    if (!index.empty()) {
        Utils::exitWithMessage("You have uncommitted changes.");
    }

    auto branches = Repository::getBranchRefs();
    auto it = branches.find(name);
    if (it == branches.end()) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }
    std::string given_ref = it -> second;

    std::string head_path = Utils::join(Repository::getGitliteDir(), "HEAD");
    std::string current_ref = Utils::readContentsAsString(head_path);
    if (!current_ref.empty() && current_ref.back() == '\n') {
        current_ref.pop_back();
    }
    if (current_ref == given_ref) {
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    }

    // 2. Find the split point
    std::string current_id = Repository::getHeadCommitId();
    std::string given_path = Utils::join(Repository::getGitliteDir(), given_ref);
    std::string given_id = Utils::readContentsAsString(given_path);
    if (!given_id.empty() && given_id.back() == '\n') {
        given_id.pop_back();
    }
    std::string split_id = Repository::findSplitPoint(current_id, given_id);
    // 3. Handle ancestor and fast-forward cases
    if(split_id == given_id) {
        Utils::exitWithMessage("Given branch is an ancestor of the current branch.");
    }

    Commit current = Repository::loadCommit(current_id);
    Commit given = Repository::loadCommit(given_id);
    if (split_id == current_id) {
        Repository::restoreWorkingTree(current, given, index);

        std::string current_branch_path = Utils::join(Repository::getGitliteDir(), current_ref);
        Utils::writeContents(current_branch_path, given_id + '\n');

        index.clear();
        Repository::saveIndex(index);

        std::cout << "Current branch fast-forwarded.\n";
        return;
    }

    // 4. Plan the merge using a three-way comparison
    Commit split = Repository::loadCommit(split_id);
    std::map<std::string, std::string> split_files = split.getFiles();
    std::map<std::string, std::string> current_files = current.getFiles();
    std::map<std::string, std::string> given_files = given.getFiles();
    std::set<std::string> filenames;
    for (const auto& entry : split_files) {
        filenames.insert(entry.first);
    }
    for (const auto& entry : current_files) {
        filenames.insert(entry.first);
    }
    for (const auto& entry : given_files) {
        filenames.insert(entry.first);
    }
    std::map<std::string, std::string> take_given;
    std::set<std::string> to_remove;
    std::set<std::string> conflicts;
    for (const auto& filename : filenames) {
        std::string s;
        std::string c;
        std::string g;
        if (split.hasFile(filename)) {
            s = split.getBlobId(filename);
        }
        if (current.hasFile(filename)) {
            c = current.getBlobId(filename);
        }
        if (given.hasFile(filename)) {
            g = given.getBlobId(filename);
        }

        //3
        if (c == g) {
            continue;
        }
        
        //c != g
        if (c == s) {
            if (g.empty()) {
                to_remove.insert(filename); //6
            } else {
                take_given[filename] = g; //1, 5
            }
            continue;
        }

        //c != g, c != s
        //2, 4, 7
        if (g == s) {
            continue;
        }

        conflicts.insert(filename); //8
    }

    std::map<std::string, std::string> write_contents;
    for (const auto& entry : take_given) {
        write_contents[entry.first] = Repository::loadBlob(entry.second);
    }
    for (const auto& filename : conflicts) {
        std::string current_content;
        std::string given_content;
        if (current.hasFile(filename)) {
            current_content = Repository::loadBlob(current.getBlobId(filename));
        }
        if (given.hasFile(filename)) {
            given_content = Repository::loadBlob(given.getBlobId(filename));
        }

        if (!current_content.empty() && current_content.back() != '\n') {
            current_content += '\n';
        }
        if (!given_content.empty() && given_content.back() != '\n') {
            given_content += '\n';
        }
        std::string content = "<<<<<<< HEAD\n";
        content += current_content;
        content += "=======\n";
        content += given_content;
        content += ">>>>>>>\n";
        write_contents[filename] = content;
    }

    // Check all affected paths before modifying files
    std::set<std::string> affected_files;
    for (const auto& entry : write_contents) {
        affected_files.insert(entry.first);
    }
    for (const auto& filename : to_remove) {
        affected_files.insert(filename);
    }

    IgnoreRules ignore_rules = Repository::loadIgnoreRules();
    for (const auto& filename : affected_files) {
        if (Utils::isFile(filename) && !current.hasFile(filename) && !index.hasAddition(filename)
            && !ignore_rules.isIgnored(filename)) {
            Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
        }
    }

    // 5. Apply changes and create the merge commit
    auto merged_files = current_files;
    for (const auto& filename : to_remove) {
        if (Utils::isFile(filename)) {
            Utils::restrictedDelete(filename);
        }
        merged_files.erase(filename);
    }
    for (const auto& entry : write_contents) {
        const std::string& filename = entry.first;
        const std::string& content = entry.second;
        std::string blob_id = Repository::saveBlob(content);
        Utils::writeContents(filename, content);
        merged_files[filename] = blob_id;
    }

    std::string current_name;
    for (const auto& entry : branches) {
        if (entry.second == current_ref) {
            current_name = entry.first;
            break;
        }
    }
    std::string message = "Merged " + name + " into " + current_name + ".";
    Commit merge_commit(std::time(nullptr), message, {current_id, given_id}, merged_files);
    std::string merge_id = Repository::saveCommit(merge_commit);
    std::string current_branch_path = Utils::join(Repository::getGitliteDir(), current_ref);
    Utils::writeContents(current_branch_path, merge_id + '\n');

    if (!conflicts.empty()) {
        std::cout << "Encountered a merge conflict.\n";
    }

}

// ---------------- Bonus-1：add-remote / rm-remote / push / fetch / pull ----------------

void SomeObj::addRemote(const std::string& name, const std::string& path) {
    // TODO: 保存远程仓库地址
    auto remotes = Repository::loadRemotes();
    std::string heads_dir = Utils::join(Repository::getGitliteDir(), "refs", "heads");
    std::string branch_path = Utils::join(heads_dir, name);
    if (remotes.find(name) != remotes.end() || Utils::isFile(branch_path)) {
        Utils::exitWithMessage("A remote with that name already exists.");
    }
    remotes[name] = path;
    Repository::saveRemotes(remotes);
}

void SomeObj::rmRemote(const std::string& name) {
    // TODO: 删除远程仓库信息
    auto remotes = Repository::loadRemotes();
    if (remotes.find(name) == remotes.end()) {
        Utils::exitWithMessage("A remote with that name does not exist.");
    }
    remotes.erase(name);
    Repository::saveRemotes(remotes);
}

void SomeObj::push(const std::string& remote_name, const std::string& branch_name) {
    // TODO: 将当前分支的提交推送到远程分支
    auto remotes = Repository::loadRemotes();
    auto it = remotes.find(remote_name);
    if (it == remotes.end()) {
        Utils::exitWithMessage("Remote directory not found.");
    }
    std::string remote_dir = it->second;
    if (!Utils::isDirectory(remote_dir)) {
       Utils::exitWithMessage("Remote directory not found.");
    }

    std::string current_id = Repository::getHeadCommitId();

    std::string remote_heads = Utils::join(remote_dir, "refs", "heads");
    std::string remote_branch_path = Utils::join(remote_heads, branch_name);

    if (Utils::isFile(remote_branch_path)) {
        std::string remote_id = Utils::readContentsAsString(remote_branch_path);
        if (!remote_id.empty() && remote_id.back() == '\n') {
            remote_id.pop_back();
        }
        auto ancestors = Repository::getAncestors(current_id);
        if (ancestors.find(remote_id) == ancestors.end()) {
            Utils::exitWithMessage("Please pull down remote changes before pushing.");
        }
    }
    Repository::copyObjects(Repository::getGitliteDir(), remote_dir);
    Utils::writeContents(remote_branch_path, current_id + '\n');

}

void SomeObj::fetch(const std::string& remote_name, const std::string& branch_name) {
    // TODO: 将远程分支的提交与 blob 复制到本地
    auto remotes = Repository::loadRemotes();
    auto it = remotes.find(remote_name);
    if (it == remotes.end()) {
        Utils::exitWithMessage("Remote directory not found.");
    }
    std::string remote_dir = it->second;
    if (!Utils::isDirectory(remote_dir)) {
        Utils::exitWithMessage("Remote directory not found.");
    }

    std::string remote_heads = Utils::join(remote_dir, "refs", "heads");
    std::string remote_branch_path = Utils::join(remote_heads, branch_name);
    if (!Utils::isFile(remote_branch_path)) {
        Utils::exitWithMessage("That remote does not have that branch.");
    }

    std::string remote_id = Utils::readContentsAsString(remote_branch_path);
    if (!remote_id.empty() && remote_id.back() == '\n') {
        remote_id.pop_back();
    }

    Repository::copyObjects(remote_dir, Repository::getGitliteDir());

    std::string tracking_name = remote_name + "/" + branch_name;
    std::string tracking_dir = Utils::join(Repository::getGitliteDir(), "refs", "remotes");
    std::string tracking_path = Utils::join(tracking_dir, tracking_name);
    Utils::writeContents(tracking_path, remote_id + '\n');

}

void SomeObj::pull(const std::string& remote_name, const std::string& branch_name) {
    // TODO: fetch 后将取回的分支合并到当前分支
    fetch(remote_name, branch_name);

    std::string tracking_name = remote_name + "/" + branch_name;
    merge(tracking_name);
}

// ---------------- Bonus-2：diff / show ----------------

void SomeObj::diff() {
    // TODO: 比较当前提交与工作目录并输出差异，无差异时不输出
}

void SomeObj::diffWithCommit(const std::string&) {
    // TODO: 解析 revision，比较指定提交与工作目录，无差异时不输出
}

void SomeObj::diffBetween(const std::string&, const std::string&) {
    // TODO: 解析两个 revision 并比较对应提交，无差异时不输出
}

void SomeObj::show() {
    // TODO: 显示当前提交及其相对第一父提交的差异
}

void SomeObj::show(const std::string&) {
    // TODO: 显示指定提交或标签及其相对第一父提交的差异
}
