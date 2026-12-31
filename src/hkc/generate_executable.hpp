
#pragma once

#include <expected>
#include <filesystem>
#include <string>

/** Generate a native executable for the host using LLVM.
 *
 * The executable contains a `main()` function which returns @a exit_value.
 *
 * @param executable_path The path of the executable to create.
 * @param exit_value The value returned by `main()`.
 * @return Nothing on success, or an error message.
 * @note The object file is linked by the C compiler that was used to build hkc.
 */
[[nodiscard]] std::expected<void, std::string> generate_executable(std::filesystem::path const& executable_path, int exit_value);
