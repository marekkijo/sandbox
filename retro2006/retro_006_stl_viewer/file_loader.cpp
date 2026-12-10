#include "file_loader.hpp"

#include <memory>
#include <utility>

#ifdef __EMSCRIPTEN__
# include <emscripten.h>

# include <cstdlib>

namespace {
using Callback = std::function<void(std::vector<std::byte>)>;

// clang-format off
// The page says where the files of the program are (Module.locateFile), as it does for the program itself.
EM_JS(char *, file_url, (const char *path), {
  const name = UTF8ToString(path);
  const url = Module.locateFile ? Module.locateFile(name, "") : name;
  const size = lengthBytesUTF8(url) + 1;
  const buffer = _malloc(size);
  stringToUTF8(url, buffer, size);
  return buffer;
});
// clang-format on

void loaded(void *argument, void *data, const int size) {
  const auto callback = std::unique_ptr<Callback>{static_cast<Callback *>(argument)};
  const auto *bytes = static_cast<const std::byte *>(data);
  (*callback)(std::vector<std::byte>(bytes, bytes + size));
}

void failed(void *argument) {
  const auto callback = std::unique_ptr<Callback>{static_cast<Callback *>(argument)};
  (*callback)({});
}
} // namespace

void load_file(const std::string &path, Callback done) {
  auto *url = file_url(path.c_str());
  emscripten_async_wget_data(url, new Callback{std::move(done)}, loaded, failed);
  std::free(url);
}
#else
# include <filesystem>
# include <fstream>

void load_file(const std::string &path, std::function<void(std::vector<std::byte>)> done) {
  auto bytes = std::vector<std::byte>{};
  auto error = std::error_code{};
  const auto size = std::filesystem::file_size(path, error);
  auto file = std::ifstream{path, std::ios::binary};
  if (!error && file) {
    bytes.resize(static_cast<std::size_t>(size));
    file.read(reinterpret_cast<char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!file) {
      bytes.clear();
    }
  }
  done(std::move(bytes));
}
#endif
