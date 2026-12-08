#include <iostream>
#include <fstream>
#include <string>
#include <cryptopp/aes.h>
#include <cryptopp/modes.h>
#include <cryptopp/filters.h>
#include <cryptopp/files.h>
#include <cryptopp/pwdbased.h>
#include <cryptopp/sha.h>
#include <cryptopp/osrng.h>

using namespace CryptoPP;

void EncryptFile(const std::string& inFile, const std::string& outFile, const std::string& password) {
    AutoSeededRandomPool prng;
    byte salt[8];
    prng.GenerateBlock(salt, sizeof(salt));

    byte key[AES::MAX_KEYLENGTH];
    byte iv[AES::BLOCKSIZE];

    // Выработка ключа и IV из пароля с использованием PBKDF2 и SHA-256
    PKCS5_PBKDF2_HMAC<SHA256> pbkdf;
    pbkdf.DeriveKey(key, sizeof(key), 0, (const byte*)password.data(), password.size(), salt, sizeof(salt), 10000);
    pbkdf.DeriveKey(iv, sizeof(iv), 0, (const byte*)password.data(), password.size(), salt, sizeof(salt), 10000);

    std::ofstream out(outFile, std::ios::binary);
    if (!out) throw std::runtime_error("Не удалось открыть файл для записи");
    
    // Записываем соль в начало файла, чтобы она была доступна при расшифровке
    out.write((const char*)salt, sizeof(salt));

    CBC_Mode<AES>::Encryption e;
    e.SetKeyWithIV(key, sizeof(key), iv);

    FileSource(inFile.c_str(), true,
        new StreamTransformationFilter(e,
            new FileSink(out)
        )
    );
}

void DecryptFile(const std::string& inFile, const std::string& outFile, const std::string& password) {
    std::ifstream in(inFile, std::ios::binary);
    if (!in) throw std::runtime_error("Не удалось открыть файл для чтения");

    byte salt[8];
    in.read((char*)salt, sizeof(salt));
    if (!in) throw std::runtime_error("Неверный формат зашифрованного файла");

    byte key[AES::MAX_KEYLENGTH];
    byte iv[AES::BLOCKSIZE];

    // Выработка тех же ключа и IV из пароля и прочитанной соли
    PKCS5_PBKDF2_HMAC<SHA256> pbkdf;
    pbkdf.DeriveKey(key, sizeof(key), 0, (const byte*)password.data(), password.size(), salt, sizeof(salt), 10000);
    pbkdf.DeriveKey(iv, sizeof(iv), 0, (const byte*)password.data(), password.size(), salt, sizeof(salt), 10000);

    CBC_Mode<AES>::Decryption d;
    d.SetKeyWithIV(key, sizeof(key), iv);

    // Расшифровываем остаток файла
    FileSource(in, true,
        new StreamTransformationFilter(d,
            new FileSink(outFile.c_str())
        )
    );
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Использование: " << argv[0] << " <encrypt|decrypt> <входной_файл> <выходной_файл> <пароль>" << std::endl;
        return 1;
    }

    std::string mode = argv[1];
    std::string inFile = argv[2];
    std::string outFile = argv[3];
    std::string password = argv[4];

    try {
        if (mode == "encrypt") {
            EncryptFile(inFile, outFile, password);
            std::cout << "Шифрование успешно завершено." << std::endl;
        } else if (mode == "decrypt") {
            DecryptFile(inFile, outFile, password);
            std::cout << "Расшифрование успешно завершено." << std::endl;
        } else {
            std::cerr << "Неверный режим. Используйте 'encrypt' или 'decrypt'." << std::endl;
            return 1;
        }
    } catch (const Exception& e) {
        std::cerr << "Ошибка Crypto++: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
