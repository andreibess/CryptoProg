#include <iostream>
#include <fstream>
#include <cryptopp/sha.h>
#include <cryptopp/hex.h>
#include <cryptopp/files.h>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Использование: " << argv[0] << " <имя_файла>" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Ошибка: Не удалось открыть файл " << filename << std::endl;
        return 1;
    }

    try {
        // Используем алгоритм SHA-256
        CryptoPP::SHA256 hash;
	
        // FileSource читает файл, HashFilter вычисляет хэш, HexEncoder преобразует в hex-строку
        CryptoPP::FileSource fileSource(filename.c_str(), true,
            new CryptoPP::HashFilter(hash,
                new CryptoPP::HexEncoder(
                    new CryptoPP::FileSink(std::cout)
                )
            )
        );
        std::cout << std::endl;
    } catch (const CryptoPP::Exception& e) {
        std::cerr << "Ошибка Crypto++: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
