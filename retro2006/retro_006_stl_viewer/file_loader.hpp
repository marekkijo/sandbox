#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

/**
 * @brief Loads a file that sits next to the program and calls back with its bytes, or with none if it cannot be read.
 *
 * On the desktop the file is read at once. On the web it is downloaded, and the call comes back when it has arrived:
 * the models stay out of the first download and only the ones looked at are fetched.
 */
void load_file(const std::string &path, std::function<void(std::vector<std::byte>)> done);
