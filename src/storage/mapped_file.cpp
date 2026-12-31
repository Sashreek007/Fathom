// Reads a file as if it were already in memory. Uses pattern P1.
#include "storage/mapped_file.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include <cerrno>
#include <system_error>

#include "common/unique_fd.h"

namespace fathom::storage {

// Linux functions say that they failed by returning a special number, and leave the
// reason in errno. The next call can change errno, so this has to come right after.
static common::Error linux_error(const char* problem, const std::string& path) {
  const std::string reason = std::generic_category().message(errno);
  return common::Error{problem + path + ": " + reason};
}

common::Result<MappedFile> MappedFile::open(const std::string& path) {
  const common::UniqueFd file(::open(path.c_str(), O_RDONLY));
  if (file.get() < 0) return linux_error("can't open ", path);

  struct stat details = {};
  if (::fstat(file.get(), &details) != 0) return linux_error("can't get the size of ", path);
  if (!S_ISREG(details.st_mode)) return common::Error{path + " isn't a file"};  // maybe a folder

  const auto size = static_cast<size_t>(details.st_size);
  if (size == 0) return MappedFile({});  // Linux refuses to map an empty file

  void* start = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, file.get(), 0);
  if (start == MAP_FAILED) return linux_error("can't map ", path);

  // The file gets closed here. The mapping doesn't need it to stay open.
  return MappedFile(std::span(static_cast<const std::byte*>(start), size));
}

MappedFile::~MappedFile() {
  if (bytes_.empty()) return;  // nothing was mapped, or it was handed over
  ::munmap(const_cast<std::byte*>(bytes_.data()), bytes_.size());
}

}  // namespace fathom::storage
