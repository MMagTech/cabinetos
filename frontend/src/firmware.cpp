// Where each system's firmware is; what each part is for is in firmware.h.

#include "firmware.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>

#include "storage.h"

namespace firmware {
namespace {

// What is in `dir`, of one kind (S_IFREG, S_IFDIR) and never a link, by name
// in order.
std::vector<std::string> namesIn(const std::string& dir, mode_t kind) {
    std::vector<std::string> names;
    if (DIR* d = ::opendir(dir.c_str())) {
        while (const dirent* e = ::readdir(d)) {
            const std::string n = e->d_name;
            struct stat st;
            if (n != "." && n != ".." && ::lstat((dir + "/" + n).c_str(), &st) == 0 &&
                (st.st_mode & S_IFMT) == kind)
                names.push_back(n);
        }
        ::closedir(d);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::string baseName(const std::string& path) { return path.substr(path.find_last_of('/') + 1); }

}  // namespace

std::string dir(const std::string& platform) {
    return storage::biosDir() + "/" + storage::platformSegment(platform);
}

bool placeForCores(const std::string& name, const std::string& target) {
    const std::string link = storage::systemDir() + "/" + name;
    char was[4096];
    const ssize_t n = ::readlink(link.c_str(), was, sizeof was);
    if (n > 0 && std::string(was, static_cast<size_t>(n)) == target) return true;
    const std::string fresh = link + ".new";
    ::unlink(fresh.c_str());
    if (::symlink(target.c_str(), fresh.c_str()) == 0 &&
        ::rename(fresh.c_str(), link.c_str()) == 0)
        return true;
    std::fprintf(stderr, "[firmware] could not link %s to %s: %s\n", link.c_str(), target.c_str(),
                 std::strerror(errno));
    ::unlink(fresh.c_str());
    return false;
}

void adopt(const std::string& platform, const std::string& fileName, int64_t sizeBytes) {
    static std::mutex one;   // a Play and a read of the library can both ask
    const std::lock_guard<std::mutex> lock(one);
    const std::string name = storage::safeSegment(fileName);
    const std::string from = storage::systemDir() + "/" + name, to = dir(platform) + "/" + name;
    struct stat st;
    if (::lstat(from.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || sizeBytes <= 0 ||
        st.st_size != sizeBytes || storage::exists(to))
        return;
    storage::makeDirs(dir(platform));
    // The same file under both names, then the old one a link: at no moment is
    // it missing from either place.
    if (::link(from.c_str(), to.c_str()) != 0) {
        std::fprintf(stderr, "[firmware] could not move %s to %s: %s\n", from.c_str(), to.c_str(),
                     std::strerror(errno));
        return;
    }
    if (placeForCores(name, to))
        std::fprintf(stderr, "[firmware] %s is in %s now\n", name.c_str(), dir(platform).c_str());
}

std::vector<std::string> filesOf(const std::string& platform) {
    std::vector<std::string> out;
    for (const std::string& n : namesIn(dir(platform), S_IFREG))
        out.push_back(dir(platform) + "/" + n);
    return out;
}

void linkForCores(const std::string& platform) {
    for (const std::string& f : filesOf(platform)) placeForCores(baseName(f), f);
}

std::vector<std::string> files() {
    std::vector<std::string> sorted;
    std::set<std::string> names;
    for (const std::string& p : namesIn(storage::biosDir(), S_IFDIR))
        for (const std::string& f : filesOf(p)) {
            sorted.push_back(f);
            names.insert(baseName(f));
        }
    std::vector<std::string> out;
    for (const std::string& n : namesIn(storage::systemDir(), S_IFREG))
        if (!names.count(n)) out.push_back(storage::systemDir() + "/" + n);
    out.insert(out.end(), sorted.begin(), sorted.end());
    return out;
}

std::string named(const std::string& fileName) {
    std::string found;
    for (const std::string& f : files())
        if (baseName(f) == fileName) found = f;
    return found;
}

}  // namespace firmware
