#include "midicontrol/recording.hpp"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>

namespace mc::recording {

std::string reservePath(const std::string& folder, std::time_t t) {
    char stamp[32];
    std::tm tm {};
    localtime_r(&t, &tm);
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%S", &tm);
    const std::string base = folder + "/" + stamp;
    for (int n = 1; n <= 99; ++n) {
        std::string path = base + (n == 1 ? std::string() : "-" + std::to_string(n)) + ".mid";
        int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
        if (fd >= 0) {
            // BENCH 10.6: the container runs as root; hand the file to the folder's owner (install.sh makes that the
            // host user) so the church PC user can move or delete recordings. arecordmidi rewrites it in place, so
            // the owner stays. Best effort: a failed chown still leaves a usable root-owned recording.
            struct stat dir {};
            if (::geteuid() == 0 && ::stat(folder.c_str(), &dir) == 0 && dir.st_uid != 0)
                (void)::fchown(fd, dir.st_uid, dir.st_gid);
            ::close(fd);
            return path;
        }
        if (errno != EEXIST) return {};
    }
    return {};
}

}  // namespace mc::recording
