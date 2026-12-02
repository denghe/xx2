#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STBIW_NO_STDIO
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include "space_linker.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

namespace {

struct Options {
    fs::path inputDirectory = fs::current_path();
    bool recursive{};
    bool overwrite{};
    bool showHelp{};
    std::uint8_t blackThreshold{};
    std::uint8_t alphaThreshold{1};
};

struct ImageData {
    int width{};
    int height{};
    int sourceChannels{};
    std::vector<std::uint8_t> rgba;
};

std::string WideToUtf8(std::wstring const& value) {
#ifdef _WIN32
    if (value.empty()) return {};
    if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::runtime_error("command-line argument is too long");
    }
    auto const length = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                                             nullptr, 0, nullptr, nullptr);
    if (length <= 0) throw std::runtime_error("failed to convert Windows text to UTF-8");
    std::string result(static_cast<std::size_t>(length), '\0');
    if (!WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                             result.data(), length, nullptr, nullptr)) {
        throw std::runtime_error("failed to convert Windows text to UTF-8");
    }
    return result;
#else
    return std::string(value.begin(), value.end());
#endif
}

std::string PathToUtf8(fs::path const& path) {
#ifdef _WIN32
    return WideToUtf8(path.native());
#else
    auto const value = path.u8string();
    return std::string(reinterpret_cast<char const*>(value.data()), value.size());
#endif
}

fs::path PathFromUtf8(std::string const& value) {
#ifdef _WIN32
    if (value.empty()) return {};
    if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::runtime_error("path is too long");
    }
    auto const length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                             static_cast<int>(value.size()), nullptr, 0);
    if (length <= 0) throw std::runtime_error("path is not valid UTF-8");
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                             static_cast<int>(value.size()), result.data(), length)) {
        throw std::runtime_error("path is not valid UTF-8");
    }
    return fs::path(std::move(result));
#else
    return fs::u8path(value);
#endif
}

std::uint8_t ParseByte(std::string const& option, std::string const& value) {
    unsigned int parsed{};
    auto const* begin = value.data();
    auto const* end = begin + value.size();
    auto const result = std::from_chars(begin, end, parsed);
    if (result.ec != std::errc{} || result.ptr != end || parsed > 255) {
        throw std::runtime_error(option + " expects a value from 0 to 255");
    }
    return static_cast<std::uint8_t>(parsed);
}

void PrintHelp() {
    std::cout << R"(space_linker [input-directory] [options]

Open the shortest four-way channels from black dead zones to the outside.
Outputs pass_<filename>.png next to each source image.

Options:
  --recursive                 Scan subdirectories too.
  --overwrite                 Replace existing pass_ output files.
  --black-threshold <0..255>  Treat RGB values at or below this maximum as black (default: 0).
  --alpha-threshold <0..255>  Ignore pixels below this alpha as black (default: 1).
  --help                      Show this help.

Without an input directory, scans the current working directory.
    )" << '\n';

}

Options ParseOptions(std::vector<std::string> const& args) {
    Options options;
    bool inputSet{};
    for (std::size_t i = 0; i < args.size(); ++i) {
        auto const& arg = args[i];
        if (arg == "--help" || arg == "-h") {
            options.showHelp = true;
        } else if (arg == "--recursive") {
            options.recursive = true;
        } else if (arg == "--overwrite") {
            options.overwrite = true;
        } else if (arg == "--black-threshold" || arg == "--alpha-threshold") {
            if (i + 1 >= args.size()) throw std::runtime_error(arg + " requires a value");
            auto const value = ParseByte(arg, args[++i]);
            if (arg == "--black-threshold") options.blackThreshold = value;
            else options.alphaThreshold = value;
        } else if (!arg.empty() && arg[0] == '-') {
            throw std::runtime_error("unknown option: " + arg);
        } else if (!inputSet) {
            options.inputDirectory = PathFromUtf8(arg);
            inputSet = true;
        } else {
            throw std::runtime_error("only one input directory may be supplied");
        }
    }
    return options;
}

bool HasPassPrefix(fs::path const& path) {
    return PathToUtf8(path.filename()).starts_with("pass_");
}

bool IsPng(fs::path const& path) {
    auto extension = PathToUtf8(path.extension());
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return extension == ".png";
}

std::vector<fs::path> CollectPngs(Options const& options) {
    if (!fs::is_directory(options.inputDirectory)) {
        throw std::runtime_error("input directory does not exist: " + PathToUtf8(options.inputDirectory));
    }

    std::vector<fs::path> files;
    auto add = [&](fs::directory_entry const& entry) {
        std::error_code error;
        if (!entry.is_regular_file(error) || error) return;
        auto const path = entry.path();
        if (IsPng(path) && !HasPassPrefix(path)) files.push_back(path);
    };

    if (options.recursive) {
        for (auto const& entry : fs::recursive_directory_iterator(
                 options.inputDirectory, fs::directory_options::skip_permission_denied)) {
            add(entry);
        }
    } else {
        for (auto const& entry : fs::directory_iterator(
                 options.inputDirectory, fs::directory_options::skip_permission_denied)) {
            add(entry);
        }
    }

    std::sort(files.begin(), files.end(), [](fs::path const& a, fs::path const& b) {
        return PathToUtf8(a) < PathToUtf8(b);
    });
    return files;
}

ImageData LoadImage(fs::path const& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("could not open input PNG");
    auto const length = static_cast<std::streamoff>(input.tellg());
    if (length <= 0 || static_cast<std::uintmax_t>(length) > static_cast<std::uintmax_t>(INT_MAX)) {
        throw std::runtime_error("PNG is empty or too large for stb_image");
    }

    std::vector<std::uint8_t> encoded(static_cast<std::size_t>(length));
    input.seekg(0);
    input.read(reinterpret_cast<char*>(encoded.data()), static_cast<std::streamsize>(encoded.size()));
    if (!input) throw std::runtime_error("failed to read input PNG");

    int width{};
    int height{};
    int sourceChannels{};
    auto* decoded = stbi_load_from_memory(encoded.data(), static_cast<int>(encoded.size()),
                                           &width, &height, &sourceChannels, 4);
    if (!decoded) {
        auto const* reason = stbi_failure_reason();
        throw std::runtime_error(std::string("failed to decode PNG") +
                                 (reason ? ": " + std::string(reason) : ""));
    }
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> image(decoded, &stbi_image_free);

    if (width <= 0 || height <= 0 || width > INT_MAX / 4) {
        throw std::runtime_error("invalid PNG dimensions");
    }
    auto const pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    if (pixelCount > std::numeric_limits<std::size_t>::max() / 4) {
        throw std::runtime_error("PNG dimensions are too large");
    }

    ImageData result;
    result.width = width;
    result.height = height;
    result.sourceChannels = sourceChannels;
    result.rgba.assign(decoded, decoded + pixelCount * 4);
    return result;
}

std::vector<std::uint8_t> MakeBlackMask(ImageData const& image, Options const& options) {
    auto const pixelCount = static_cast<std::size_t>(image.width) * image.height;
    std::vector<std::uint8_t> black(pixelCount);
    for (std::size_t i = 0; i < pixelCount; ++i) {
        auto const* pixel = image.rgba.data() + i * 4;
        auto const brightest = std::max({pixel[0], pixel[1], pixel[2]});
        if (pixel[3] >= options.alphaThreshold && brightest <= options.blackThreshold) {
            black[i] = 1;
        }
    }
    return black;
}

fs::path MakeOutputPath(fs::path const& input) {
#ifdef _WIN32
    auto const name = std::wstring(L"pass_") + input.filename().native();
    return input.parent_path() / fs::path(name);
#else
    return input.parent_path() / ("pass_" + input.filename().string());
#endif
}

fs::path MakeTemporaryPath(fs::path const& output) {
    for (unsigned int suffix = 0; suffix < 10000; ++suffix) {
        auto temporary = output;
        temporary += ".tmp." + std::to_string(suffix);
        std::error_code error;
        if (!fs::exists(temporary, error) && !error) return temporary;
    }
    throw std::runtime_error("could not find a temporary output name");
}

void WriteAtomically(fs::path const& output,
                     std::uint8_t const* bytes,
                     std::size_t length,
                     bool overwrite) {
    auto const temporary = MakeTemporaryPath(output);
    try {
        {
            std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
            if (!file) throw std::runtime_error("could not create temporary output file");
            file.write(reinterpret_cast<char const*>(bytes), static_cast<std::streamsize>(length));
            file.close();
            if (!file) throw std::runtime_error("failed to write temporary output file");
        }

#ifdef _WIN32
        auto const flags = MOVEFILE_WRITE_THROUGH | (overwrite ? MOVEFILE_REPLACE_EXISTING : 0);
        if (!MoveFileExW(temporary.c_str(), output.c_str(), flags)) {
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(),
                                    "could not move temporary PNG into place");
        }
#else
        if (!overwrite && fs::exists(output)) {
            throw std::runtime_error("output already exists");
        }
        fs::rename(temporary, output);
#endif
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        throw;
    }
}

struct ProcessResult {
    bool skipped{};
    std::size_t blackPixels{};
    std::size_t deadZones{};
    std::size_t tunnels{};
    std::size_t channelPixels{};
};

ProcessResult ProcessOne(fs::path const& inputPath, Options const& options) {
    auto const outputPath = MakeOutputPath(inputPath);
    std::error_code error;
    if (fs::exists(outputPath, error) && !options.overwrite) {
        return {.skipped = true};
    }
    if (error) throw std::system_error(error, "could not inspect output path");

    auto image = LoadImage(inputPath);
    auto black = MakeBlackMask(image, options);
    auto repair = space_linker::LinkDeadZones(black, image.width, image.height);
    if (repair.stats.unreachableBlackPixels != 0) {
        throw std::runtime_error("algorithm left black pixels unreachable from the outer ring");
    }

    for (std::size_t i = 0; i < repair.channelMask.size(); ++i) {
        if (!repair.channelMask[i]) continue;
        auto* pixel = image.rgba.data() + i * 4;
        pixel[0] = 0;
        pixel[1] = 0;
        pixel[2] = 0;
        pixel[3] = 255;
    }

    int encodedLength{};
    std::unique_ptr<unsigned char, decltype(&std::free)> encoded(
        stbi_write_png_to_mem(image.rgba.data(), image.width * 4, image.width, image.height, 4,
                              &encodedLength),
        &std::free);
    if (!encoded || encodedLength <= 0) throw std::runtime_error("failed to encode output PNG");

    WriteAtomically(outputPath, encoded.get(), static_cast<std::size_t>(encodedLength), options.overwrite);

    auto const outputImage = LoadImage(outputPath);
    if (outputImage.width != image.width || outputImage.height != image.height) {
        throw std::runtime_error("output dimensions changed");
    }
    auto const outputMask = MakeBlackMask(outputImage, options);
    if (space_linker::CountUnreachableBlack(outputMask, outputImage.width, outputImage.height) != 0) {
        throw std::runtime_error("saved PNG contains black pixels unreachable from the outer ring");
    }
    for (std::size_t i = 0; i < repair.channelMask.size(); ++i) {
        if (repair.channelMask[i]) continue;
        auto const* before = image.rgba.data() + i * 4;
        auto const* after = outputImage.rgba.data() + i * 4;
        if (!std::equal(before, before + 4, after)) {
            throw std::runtime_error("output changed a pixel outside the new channels");
        }
    }

    return {
        .skipped = false,
        .blackPixels = repair.stats.originalBlackPixels,
        .deadZones = repair.stats.deadZoneCount,
        .tunnels = repair.stats.tunnelCount,
        .channelPixels = repair.stats.connectorPixels
    };
}

int Run(std::vector<std::string> const& args) {
    auto const options = ParseOptions(args);
    if (options.showHelp) {
        PrintHelp();
        return 0;
    }

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    auto const files = CollectPngs(options);
    std::cout << "space_linker: " << PathToUtf8(options.inputDirectory)
              << (options.recursive ? " (recursive)" : "") << '\n'
              << "PNG files: " << files.size() << '\n';

    std::size_t processed{};
    std::size_t skipped{};
    std::size_t failed{};
    for (auto const& path : files) {
        try {
            auto const result = ProcessOne(path, options);
            if (result.skipped) {
                ++skipped;
                std::cout << "skip  " << PathToUtf8(path) << " (pass_ output already exists)\n";
                continue;
            }
            ++processed;
            std::cout << "done  " << PathToUtf8(path)
                      << " | black=" << result.blackPixels
                      << " dead-zones=" << result.deadZones
                      << " tunnels=" << result.tunnels
                      << " channel-pixels=" << result.channelPixels
                      << " | " << PathToUtf8(MakeOutputPath(path)) << '\n';
        } catch (std::exception const& e) {
            ++failed;
            std::cerr << "fail  " << PathToUtf8(path) << ": " << e.what() << '\n';
        }
    }

    std::cout << "finished: processed=" << processed << " skipped=" << skipped << " failed=" << failed << '\n';
    return failed ? 1 : 0;
}

} // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    (void)argc;
    (void)argv;
    int wideCount{};
    auto** wideArgs = CommandLineToArgvW(GetCommandLineW(), &wideCount);
    if (!wideArgs) {
        std::cerr << "failed to read command line\n";
        return 1;
    }
    std::vector<std::string> args;
    try {
        for (int i = 1; i < wideCount; ++i) args.push_back(WideToUtf8(wideArgs[i]));
        LocalFree(wideArgs);
        wideArgs = nullptr;
        return Run(args);
    } catch (std::exception const& e) {
        if (wideArgs) LocalFree(wideArgs);
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
#else
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(argc > 1 ? argc - 1 : 0));
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    try {
        return Run(args);
    } catch (std::exception const& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
#endif
}
