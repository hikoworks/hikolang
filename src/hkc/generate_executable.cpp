
#include "generate_executable.hpp"
#include "utility/defer.hpp"
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Verifier.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/Program.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <array>
#include <format>
#include <memory>
#include <system_error>

// LLVM expects paths to be UTF-8 encoded, also on Windows.
[[nodiscard]] static std::string to_utf8(std::filesystem::path const& path)
{
    auto const r = path.u8string();
    return std::string{r.begin(), r.end()};
}

[[nodiscard]] static std::expected<void, std::string> emit_object(std::filesystem::path const& object_path, int exit_value)
{
    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();

    auto const triple = llvm::Triple{llvm::sys::getDefaultTargetTriple()};
    auto error = std::string{};
    auto const* target = llvm::TargetRegistry::lookupTarget(triple, error);
    if (target == nullptr) {
        return std::unexpected{std::format("Unsupported target '{}': {}", triple.str(), error)};
    }

    auto const machine = std::unique_ptr<llvm::TargetMachine>{
        target->createTargetMachine(triple, "generic", "", llvm::TargetOptions{}, llvm::Reloc::PIC_)};
    if (machine == nullptr) {
        return std::unexpected{std::format("Could not create a target machine for '{}'.", triple.str())};
    }

    auto context = llvm::LLVMContext{};
    auto module = llvm::Module{"main", context};
    module.setTargetTriple(triple);
    module.setDataLayout(machine->createDataLayout());

    auto builder = llvm::IRBuilder<>{context};
    auto* const main_type = llvm::FunctionType::get(builder.getInt32Ty(), false);
    auto* const main_function = llvm::Function::Create(main_type, llvm::Function::ExternalLinkage, "main", module);
    builder.SetInsertPoint(llvm::BasicBlock::Create(context, "entry", main_function));
    builder.CreateRet(builder.getInt32(exit_value));

    if (llvm::verifyModule(module, &llvm::errs())) {
        return std::unexpected{std::string{"Generated an invalid LLVM module."}};
    }

    auto ec = std::error_code{};
    auto stream = llvm::raw_fd_ostream{to_utf8(object_path), ec, llvm::sys::fs::OF_None};
    if (ec) {
        return std::unexpected{std::format("Could not open '{}': {}", object_path.string(), ec.message())};
    }

    auto pass_manager = llvm::legacy::PassManager{};
    if (machine->addPassesToEmitFile(pass_manager, stream, nullptr, llvm::CodeGenFileType::ObjectFile)) {
        return std::unexpected{std::format("Target '{}' can not emit object files.", triple.str())};
    }
    pass_manager.run(module);

    stream.close();
    if (stream.has_error()) {
        auto const message = stream.error().message();
        stream.clear_error();
        return std::unexpected{std::format("Could not write '{}': {}", object_path.string(), message)};
    }

    return {};
}

[[nodiscard]] std::expected<void, std::string> generate_executable(std::filesystem::path const& executable_path, int exit_value)
{
#ifdef _WIN32
    auto const object_extension = ".obj";
#else
    auto const object_extension = ".o";
#endif
    auto object_path = executable_path;
    // Append, instead of replace, the extension so that it never equals the executable path.
    object_path += object_extension;

    auto const remove_object = hk::defer{[&] {
        auto ec = std::error_code{};
        std::filesystem::remove(object_path, ec);
    }};

    if (auto r = emit_object(object_path, exit_value); not r) {
        return r;
    }

    auto const linker = llvm::StringRef{HK_LINKER};
    auto const object_argument = to_utf8(object_path);
    auto const executable_argument = to_utf8(executable_path);
    auto const arguments = std::array<llvm::StringRef, 4>{linker, object_argument, "-o", executable_argument};

    auto error = std::string{};
    if (auto const exit_code = llvm::sys::ExecuteAndWait(linker, arguments, std::nullopt, {}, 0, 0, &error); exit_code != 0) {
        return std::unexpected{std::format("Linker '{}' failed with exit code {}. {}", linker.str(), exit_code, error)};
    }

    return {};
}
