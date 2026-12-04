#include "updates.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>

#include "storage.h"

namespace updates {

bool handles(const std::string& platformSlug) {
    return platformSlug == "switch" || platformSlug == "ps3" || platformSlug == "xbox360";
}

std::vector<romm::RomFile> of(const std::vector<romm::RomFile>& files,
                              const std::string& platformSlug) {
    std::vector<romm::RomFile> out;
    if (!handles(platformSlug)) return out;
    for (const romm::RomFile& f : files)
        if (f.category == "update" || f.category == "dlc") out.push_back(f);
    return out;
}

std::string place(const romm::RomFile& f) {
    return f.category + "/" + storage::safeSegment(f.fileName);
}

std::vector<std::string> dropGone(const std::string& entry,
                                  const std::vector<romm::RomFile>& listed) {
    std::vector<std::string> keep, removed;
    for (const romm::RomFile& f : listed) keep.push_back(place(f));
    for (const char* sub : {"update", "dlc"}) {
        const std::string dir = entry + "/" + sub;
        DIR* d = ::opendir(dir.c_str());
        if (!d) continue;
        std::vector<std::string> names;
        while (struct dirent* e = ::readdir(d))
            if (e->d_name[0] != '.') names.push_back(e->d_name);
        ::closedir(d);
        for (const std::string& n : names) {
            const std::string rel = std::string(sub) + "/" + n;
            if (std::find(keep.begin(), keep.end(), rel) != keep.end()) continue;
            struct stat st;
            const std::string p = entry + "/" + rel;
            if (::lstat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode) && ::unlink(p.c_str()) == 0) {
                std::fprintf(stderr, "[launch] removed %s, no longer on the server\n", p.c_str());
                removed.push_back(rel);
            }
        }
    }
    return removed;
}

}  // namespace updates
