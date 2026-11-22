#include "BMP.h"
#include <fstream>

static std::uint16_t ReadUInt16(const std::uint8_t* p)
{
	return static_cast<std::uint16_t>(p[0]) | (static_cast<std::uint16_t>(p[1]) << 8);
}

static std::uint32_t ReadUInt32(const std::uint8_t* p)
{
	return static_cast<std::uint32_t>(p[0]) |
		(static_cast<std::uint32_t>(p[1]) << 8) |
		(static_cast<std::uint32_t>(p[2]) << 16) |
		(static_cast<std::uint32_t>(p[3]) << 24);
}

bool FileExists(const std::string& path)
{
	std::ifstream file(path, std::ios::binary);
	if (!file.is_open())
	{
		return false;
	}
	file.close();
	return true;
}

bool LoadBMP(const std::string& path, Image& image, std::string& error)
{
	std::ifstream file(path, std::ios::binary);
	if (!file.is_open())
	{
		error = "Failed to open file: " + path;
		return false;
	}

	constexpr std::size_t base_header_size = 54;
	char h[base_header_size];

	file.read(h, static_cast<std::streamsize>(base_header_size));
	std::streamsize bytes_read = file.gcount();
	if (bytes_read != static_cast<std::streamsize>(base_header_size))
	{
		file.close();
		error = "file truncated (headers)";
		return false;
	}

	std::string header_str(h, static_cast<std::size_t>(bytes_read));
	std::uint8_t header_bytes[base_header_size];
	for (std::size_t i = 0; i < header_str.size(); ++i)
	{
		header_bytes[i] = static_cast<std::uint8_t>(header_str[i]);
	}

	if (header_bytes[0] != 'B' || header_bytes[1] != 'M')
	{
		file.close();
		error = "not a BMP file";
		return false;
	}

	std::uint32_t pixel_offset = ReadUInt32(header_bytes + 10);
	std::uint32_t info_size = ReadUInt32(header_bytes + 14);
	std::int32_t width = static_cast<std::int32_t>(ReadUInt32(header_bytes + 18));
	std::int32_t height = static_cast<std::int32_t>(ReadUInt32(header_bytes + 22));
	std::uint16_t planes = ReadUInt16(header_bytes + 26);
	std::uint16_t bits_per_pixel = ReadUInt16(header_bytes + 28);
	std::uint32_t compression = ReadUInt32(header_bytes + 30);



	std::uint64_t row_size = ((static_cast<std::uint64_t>(width) * 3 + 3) / 4) * 4;
	std::uint64_t data_size = row_size * static_cast<std::uint64_t>(height);
	if (data_size > (1ull << 30) || pixel_offset > (1u << 20))
	{
		file.close();
		error = "Image too large";
		return false;
	}

	image.width = width;
	image.height = height;
	image.row_size = static_cast<std::size_t>(row_size);

	file.clear();
	file.seekg(0, std::ios::beg);

	image.header.assign(pixel_offset, 0);
	file.read(reinterpret_cast<char*>(image.header.data()),
		static_cast<std::streamsize>(pixel_offset));

	file.clear();
	file.seekg(static_cast<std::streamoff>(pixel_offset), std::ios::beg);

	image.pixel.assign(static_cast<std::size_t>(data_size), 0);
	file.read(reinterpret_cast<char*>(image.pixel.data()),
		static_cast<std::streamsize>(image.pixel.size()));
	std::streamsize pixel_bytes_read = file.gcount();

	file.close();

	
	return true;
}

bool SaveBMP(const std::string& path, const Image& image, std::string& error)
{
	if (image.header.size() < 54 || image.pixel.empty())
	{
		error = "invalid image data";
		return false;
	}

	if (FileExists(path))
	{
		error = "destination file already exists: " + path;
		return false;
	}

	std::ofstream file(path, std::ios::binary);
	if (!file.is_open())
	{
		error = "failed to create output file: " + path;
		return false;
	}

	file.write(reinterpret_cast<const char*>(image.header.data()),
		static_cast<std::streamsize>(image.header.size()));
	if (!file.good())
	{
		file.close();
		error = "failed to write BMP header";
		return false;
	}

	file.write(reinterpret_cast<const char*>(image.pixel.data()),
		static_cast<std::streamsize>(image.pixel.size()));
	if (!file.good())
	{
		file.close();
		error = "failed to write BMP pixels";
		return false;
	}

	file.close();
	return true;
}

std::size_t ComponentCount(const Image& image)
{
	if (image.width <= 0 || image.height <= 0)
	{
		return 0;
	}
	return static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 3;
}

std::size_t ComponentIndex(const Image& image, std::size_t component)
{
	std::size_t components_per_row = static_cast<std::size_t>(image.width) * 3;
	std::size_t row = component / components_per_row;
	std::size_t col_byte = component % components_per_row;
	return row * image.row_size + col_byte;
}