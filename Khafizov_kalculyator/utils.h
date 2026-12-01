#pragma once
#include <iostream>
#include <sstream>
#include <string>
#include <limits>
#include <stdexcept>

class redirect_output_wrapper
{
	std::ostream& stream;
	std::streambuf* const old_buf;
public:
	redirect_output_wrapper(std::ostream& src)
		: stream(src), old_buf(src.rdbuf())
	{
	}
	~redirect_output_wrapper()
	{
		stream.rdbuf(old_buf);
	}
	void redirect(std::ostream& dest)
	{
		stream.rdbuf(dest.rdbuf());
	}
};

inline std::string ReadRawLine(std::istream& in, const std::string& prompt)
{
	std::string line;
	std::cout << prompt;
	if (!std::getline(in, line))
		throw std::runtime_error("Input stream closed");
	std::cerr << prompt << line << std::endl;
	return line;
}

inline std::string ReadLine(std::istream& in, const std::string& prompt)
{
	while (true)
	{
		std::string line = ReadRawLine(in, prompt);
		if (line.find_first_not_of(" \t") != std::string::npos)
			return line;
		std::cout << "The string cann		ot be empty.\n";
	}
}

template <typename T>
T ReadNumber(std::istream& in, const std::string& prompt,
	T min = std::numeric_limits<T>::lowest(), T max = std::numeric_limits<T>::max())
{
	while (true)
	{
		std::istringstream ss(ReadRawLine(in, prompt));
		T value;
		char extra;
		if (ss >> value && !(ss >> extra) && value >= min && value <= max)
			return value;
		std::cout << "Invalid input. Try again.\n";
	}
}
