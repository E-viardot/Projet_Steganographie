#include "BMP.h"
#include "Encoder.h"
#include "Message.h"
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
	if (argc < 2)
	{
		std::cout << "encode <source.bmp> <dest.bmp> <message> [cle]\n"
			<< "decode <source.bmp> [cle]\n";
		return 1;
	}

	std::string cmd = argv[1];

	if (cmd == "encode")
	{
		if (argc != 5 && argc != 6)
		{
			std::cerr << "Erreur: arguments encode invalides\n";
			return 1;
		}

		std::string source = argv[2];
		std::string dest = argv[3];
		std::string text = argv[4];
		std::string key = (argc == 6) ? argv[5] : "";

		if (source == dest)
		{
			std::cerr << "Erreur: source et destination identiques\n";
			return 1;
		}

		Message msg(text, key);
		Image image;
		std::string error;

		if (!LoadBMP(source, image, error) ||
			!EncodeMessage(image, msg.getText(), msg.getKey(), error) ||
			!SaveBMP(dest, image, error))
		{
			std::cerr << "Erreur: " << error << "\n";
			return 1;
		}

		std::cout << "Encode OK\n";
		return 0;
	}

	if (cmd == "decode")
	{
		if (argc != 3 && argc != 4)
		{
			std::cerr << "Erreur: arguments decode invalides\n";
			return 1;
		}

		std::string source = argv[2];
		std::string key = (argc == 4) ? argv[3] : "";

		Image image;
		std::string decoded;
		std::string error;

		if (!LoadBMP(source, image, error) ||
			!DecodeMessage(image, key, decoded, error))
		{
			std::cerr << "Erreur: " << error << "\n";
			return 1;
		}

		Message msg(decoded, key);
		std::cout << msg.getText() << "\n";
		return 0;
	}

	std::cerr << "Commande inconnue: " << cmd << "\n";
	return 1;
}