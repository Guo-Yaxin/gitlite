#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <set>
#include "Commit.h"
#include "Index.h"
#include "IgnoreRules.h"

// 建议类：抽象仓库的持久化状态，包括 HEAD、分支、标签、暂存区与对象库；
// 可自由扩充或重新设计。
// 注意：main.cpp 的 checkCWD 依赖 getGitliteDir()，请保留该方法。
class Repository {
public:
    // 元数据目录名，即 ".gitlite"
    static std::string getGitliteDir();
    static std::string getObjPath(const std::string& category, const std::string& id);
    static std::string saveCommit(const Commit& commit);
    static std::string saveBlob(const std::string& content);
    static void saveIndex(const Index& index);
    static void createBranches(const std::string& branch_name, const std::string& commit_id);
    static Commit loadCommit(const std::string& id);
    static Index loadIndex();
    static IgnoreRules loadIgnoreRules();
    static std::string getHeadCommitId(); 
    static void createTag(const std::string& name, const std::string& commit_id);
    static std::map<std::string, std::string> getTag();
    static std::vector<std::string> getCommitIds();
    static std::string resolveRevision(const std::string& revision);
    static std::vector<std::string> getRefCommitIds();
    static std::string loadBlob(const std::string& id);
    static void restoreWorkingTree(const Commit& current, const Commit& target, const Index& index);
    static std::set<std::string> getAncestors(const std::string& id);
    static std::string findSplitPoint(const std::string& current_id, const std::string& given_id);
    static void saveRemotes(const std::map<std::string, std::string>& remotes);
    static std::map<std::string, std::string> loadRemotes();
    static std::map<std::string, std::string> getBranchRefs();
    static void copyObjects(const std::string& source_dir, const std::string& target_dir);
};


#endif // REPOSITORY_H
