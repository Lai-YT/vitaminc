#ifndef VITAMINC_INCLUDE_DRIVER_FILESYSTEM_HPP_
#define VITAMINC_INCLUDE_DRIVER_FILESYSTEM_HPP_

#include <string>

class TempFile {
 public:
  static TempFile Create(const std::string& ext = "");

  const std::string& Path() const {
    return path_;
  }

  TempFile(const TempFile&) = delete;
  TempFile& operator=(const TempFile&) = delete;

  TempFile(TempFile&& that) noexcept;
  TempFile& operator=(TempFile&& that) noexcept;

  ~TempFile() noexcept;

 private:
  std::string path_;

  /// @note Do not call the constructor directly; call the static constructor.
  explicit TempFile(std::string path);
};

#endif  // VITAMINC_INCLUDE_DRIVER_FILESYSTEM_HPP_
