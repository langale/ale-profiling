#include <charconv>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <print>
#include <span>
#include <string_view>

#include <ale/lexer/lexer.hpp>

#define TO_DOUBLE(value) static_cast<long double>(value)

struct Options {
	std::size_t runs = 1;
	std::string_view input_name = "small";
};

void print_usage(const char *executable)
{
	std::cout << "Usage: " << executable
			  << " [--runs N] [--file small|medium|large]\n"
			  << "  -n, --runs N       Number of lexer runs (default: 1)\n"
			  << "  -f, --file NAME    Input fixture (default: small)\n"
			  << "  -h, --help         Show this help\n";
}

[[nodiscard]] bool parse_options(
	const std::span<char * const> argv, Options& options, bool& show_help
)
{
	for (std::size_t i = 1; i < argv.size(); ++i) {
		const std::string_view arg(argv[i]);

		if (arg == "--help" or arg == "-h") {
			print_usage(argv[0]);
			show_help = true;
			return false;
		}

		if (arg == "--runs" or arg == "-n") {
			if (++i >= argv.size()) {
				std::cerr << "Missing value for " << arg << ".\n";
				return false;
			}
			const std::string_view value(argv[i]);
			const auto [end, error] = std::from_chars(
				value.data(), value.data() + value.size(), options.runs
			);
			if (error != std::errc{} or end != value.data() + value.size() or
				options.runs == 0) {
				std::cerr << "Run count must be a positive integer.\n";
				return false;
			}
			continue;
		}

		if (arg == "--file" or arg == "-f") {
			if (++i >= argv.size()) {
				std::cerr << "Missing value for " << arg << ".\n";
				return false;
			}
			options.input_name = argv[i];
			if (options.input_name != "small" and
				options.input_name != "medium" and
				options.input_name != "large") {
				std::cerr << "Input must be one of: small, medium, large.\n";
				return false;
			}
			continue;
		}

		std::cerr << "Unknown argument: " << arg << '\n';
		return false;
	}
	return true;
}

int main(const int argc, char *argv[])
{
	Options options;
	bool show_help = false;
	if (not parse_options(
			std::span<char * const>(argv, static_cast<std::size_t>(argc)),
			options,
			show_help
		)) {
		return show_help ? 0 : 1;
	}

	const std::filesystem::path input_path =
		std::filesystem::path(ALE_PROFILING_DATA_DIR) /
		(std::string(options.input_name) + ".ale");
	const auto read_result = ale::lexer::read_file(input_path.string());
	if (not read_result) {
		std::cerr << "Could not read " << input_path << ": "
				  << read_result.error().error << '\n';
		return 1;
	}

	const auto& chars = *read_result;
	std::size_t tokens_per_run = 0;

	const auto start = std::chrono::steady_clock::now();
	for (std::size_t run = 0; run < options.runs; ++run) {
		const auto result = ale::lexer::tokenize(chars);

		if (not result) {
			const auto& error = result.error();
			std::cerr << "Could not tokenize " << input_path << " at line "
					  << error.line << ": " << error.unmatched_text << '\n';
			return 1;
		}

		tokens_per_run += result->size();
	}
	const auto stop = std::chrono::steady_clock::now();

	const double elapsed_seconds =
		std::chrono::duration<double>(stop - start).count();
	if (elapsed_seconds <= std::numeric_limits<double>::epsilon()) {
		std::cerr << "Elapsed time was too short to measure.\n";
		return 1;
	}

	const long double total_tokens =
		TO_DOUBLE(tokens_per_run) * TO_DOUBLE(options.runs);

	const long double tokens_per_second =
		total_tokens / TO_DOUBLE(elapsed_seconds);

	std::print(
		"Lexer profiling report\n"
		"  Input:          {}\n"
		"  Input bytes:    {}\n"
		"  Runs:           {}\n"
		"  Tokens per run: {}\n"
		"  Elapsed:        {:.6f} s\n"
		"  Throughput:     {:.2f} tokens/s\n",
		input_path.string(),
		chars.characters.size(),
		options.runs,
		tokens_per_run,
		elapsed_seconds,
		tokens_per_second
	);
}
