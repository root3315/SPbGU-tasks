#include <cctype>
#include <iostream>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

// Читает строку целиком; false, если ввод закрыт
bool readLine(const string& prompt, string& line) {
    cout << prompt;
    if (!getline(cin, line)) {
        cout << '\n';
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

// Буквы хранятся как коды символов: в UTF-8 русская буква занимает два байта
const u32string VOWEL_LETTERS = U"аеёиоуыэюяaeiouy";
const u32string CONSONANT_LETTERS = U"бвгджзйклмнпрстфхцчшщbcdfghjklmnpqrstvwxz";

// Разбор UTF-8 в последовательность кодов символов
u32string decodeUtf8(const string& text) {
    u32string result;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char lead = text[i++];
        int extra = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
        char32_t code = extra == 0 ? lead : (lead & (0x3F >> extra));
        for (int k = 0; k < extra && i < text.size(); ++k) {
            code = (code << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
        }
        result += code;
    }
    return result;
}

char32_t toLowerLetter(char32_t ch) {
    if ((ch >= U'A' && ch <= U'Z') || (ch >= U'А' && ch <= U'Я')) {
        return ch + 32;
    }
    return ch == U'Ё' ? U'ё' : ch;
}

void task05() {
    string text;
    if (!readLine("Введите строку:\n", text)) {
        return;
    }

    u32string symbols = decodeUtf8(text);
    int words = 0, vowels = 0, consonants = 0;
    bool insideWord = false;
    for (char32_t ch : symbols) {
        // Слово — подряд идущие непробельные символы
        if (ch < 128 && isspace(static_cast<int>(ch))) {
            insideWord = false;
        } else if (!insideWord) {
            insideWord = true;
            ++words;
        }

        char32_t lower = toLowerLetter(ch);
        if (VOWEL_LETTERS.find(lower) != u32string::npos) {
            ++vowels;
        } else if (CONSONANT_LETTERS.find(lower) != u32string::npos) {
            ++consonants;
        }
    }

    cout << "\nСимволов:  " << symbols.size() << "\n";
    cout << "Слов:      " << words << "\n";
    cout << "Гласных:   " << vowels << "\n";
    cout << "Согласных: " << consonants << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task05();
    return 0;
}
