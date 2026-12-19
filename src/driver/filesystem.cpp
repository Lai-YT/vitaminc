#include "driver/filesystem.hpp"

// NOLINTNEXTLINE(modernize-deprecated-headers)
#include <stdlib.h>  // mkstemps
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <system_error>
#include <utility>

TempFile TempFile::Create(const std::string& ext) {
  std::error_code ec;
  const auto temp_dir = std::filesystem::temp_directory_path(ec);
  if (ec) {
    std::cerr << ec.message() << '\n';
    std::exit(1);
  }

  auto pattern = (temp_dir / ("XXXXXX" + ext)).string();
  int fd = mkstemps(pattern.data(), static_cast<int>(ext.size()));
  if (fd == -1) {
    std::perror("mkstemps");
    std::exit(1);
  }

  // Only need the file to be created, not the file descriptor.
  close(fd);
  return TempFile{std::move(pattern)};
}

TempFile::TempFile(TempFile&& that) noexcept
    : path_{std::exchange(that.path_, {})} {}

TempFile& TempFile::operator=(TempFile&& that) noexcept {
  if (this != &that) {
    std::error_code ec;
    std::filesystem::remove(path_, ec);
    path_ = std::exchange(that.path_, {});
  }
  return *this;
}

TempFile::~TempFile() noexcept {
  if (!path_.empty()) {
    std::error_code ec;
    std::filesystem::remove(path_, ec);
  }
}
TempFile::TempFile(std::string path) : path_{std::move(path)} {}
