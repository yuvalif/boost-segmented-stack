#include <boost/asio.hpp>
#include <boost/asio/spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/context/fixedsize_stack.hpp>
#include <boost/context/protected_fixedsize_stack.hpp>
#include <boost/context/pooled_fixedsize_stack.hpp>
#if defined(BOOST_USE_SEGMENTED_STACKS)
#include <boost/context/segmented_stack.hpp>
#endif
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace asio = boost::asio;
namespace fs = std::filesystem;

// dont try that at home :-)
int recursive_count(std::ifstream& file, int count) {
  std::string line;
  if (std::getline(file, line)) {
    return recursive_count(file, count+1);
  }
  return count;
}

std::size_t count_lines(const fs::path& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Could not open: " << filepath << "\n";
        return 0;
    }
    return recursive_count(file, 0);
}

template <typename StackAllocator>
void spawn_coroutines(asio::io_context& io_ctx, StackAllocator alloc,
                      const std::vector<fs::path>& files,
                      std::vector<std::size_t>& results) {
    for (std::size_t i = 0; i < files.size(); ++i) {
        asio::spawn(io_ctx, std::allocator_arg, alloc,
            [&, i](asio::yield_context /*yield*/) {
                std::size_t line_count = count_lines(files[i]);
                results[i] = line_count;
                std::cout << files[i].filename().string() << ": " << line_count << " lines\n";
            }, asio::detached);
    }
}

void spawn_coroutines_default(asio::io_context& io_ctx,
                              const std::vector<fs::path>& files,
                              std::vector<std::size_t>& results) {
    for (std::size_t i = 0; i < files.size(); ++i) {
        asio::spawn(io_ctx,
            [&, i](asio::yield_context /*yield*/) {
                std::size_t line_count = count_lines(files[i]);
                results[i] = line_count;
                std::cout << files[i].filename().string() << ": " << line_count << " lines\n";
            }, asio::detached);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <directory>\n";
        return 1;
    }

    fs::path dir_path(argv[1]);
    if (!fs::is_directory(dir_path)) {
        std::cerr << dir_path << " is not a directory\n";
        return 1;
    }

    // Collect all regular files
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(dir_path)) {
        if (entry.is_regular_file()) {
            files.push_back(entry.path());
        }
    }

    if (files.empty()) {
        std::cout << "No regular files found in " << dir_path << "\n";
        return 0;
    }

    asio::io_context io_ctx;
    std::vector<std::size_t> results(files.size(), 0);

    [[maybe_unused]] static constexpr auto MAX_SIZE = 1024 * 1024;
    [[maybe_unused]] static constexpr auto MAX_SIZE_SMALL = 64 * 1024;
    [[maybe_unused]] static constexpr auto INIT_SIZE = 256 * 1024;

#if defined(STACK_DEFAULT)
    std::cout << "Using: default stack\n";
    spawn_coroutines_default(io_ctx, files, results);
#elif defined(STACK_FIXEDSIZE)
    std::cout << "Using: fixedsize_stack (1 MB)\n";
    spawn_coroutines(io_ctx,
        boost::context::fixedsize_stack(MAX_SIZE),
        files, results);
#elif defined(STACK_PROTECTED_FIXEDSIZE)
    std::cout << "Using: protected_fixedsize_stack (1 MB)\n";
    spawn_coroutines(io_ctx,
        boost::context::protected_fixedsize_stack(MAX_SIZE),
        files, results);
#elif defined(STACK_SMALL)
    std::cout << "Using: small fixedsize_stack (64 KB)\n";
    spawn_coroutines(io_ctx,
        boost::context::fixedsize_stack(MAX_SIZE_SMALL),
        files, results);
#elif defined(STACK_PROTECTED_SMALL)
    std::cout << "Using: small protected_fixedsize_stack (64 KB)\n";
    spawn_coroutines(io_ctx,
        boost::context::protected_fixedsize_stack(MAX_SIZE_SMALL),
        files, results);
#elif defined(STACK_POOLED)
    std::cout << "Using: pooled_fixedsize_stack (1 MB)\n";
    spawn_coroutines(io_ctx,
        boost::context::pooled_fixedsize_stack(MAX_SIZE),
        files, results);
#elif defined(STACK_SEGMENTED)
  #if defined(BOOST_USE_SEGMENTED_STACKS)
    std::cout << "Using: segmented_stack (512 KB initial)\n";
    spawn_coroutines(io_ctx,
        boost::context::segmented_stack(INIT_SIZE),
        files, results);
  #else
    #error "Segmented stacks require -fsplit-stack and -DBOOST_USE_SEGMENTED_STACKS"
  #endif
#else
    #error "Define one of: STACK_DEFAULT, STACK_FIXEDSIZE, STACK_PROTECTED_FIXEDSIZE, STACK_POOLED, STACK_SEGMENTED"
#endif

    // Runs until all coroutines complete
    io_ctx.run();

    // Calculate total after all coroutines are done
    std::size_t total_lines = 0;
    std::cout << "\n--- Summary ---\n";
    for (std::size_t i = 0; i < files.size(); ++i) {
        total_lines += results[i];
    }
    std::cout << "Total: " << total_lines << " lines across " << files.size() << " files\n";

    return 0;
}
