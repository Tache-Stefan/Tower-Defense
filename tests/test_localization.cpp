#include "Localization.hpp"

#include <cassert>
#include <cstring>
#include <iostream>

namespace {

void test_all_entries_non_empty() {
    for (size_t l = 0; l < loc::LANGUAGE_COUNT; ++l) {
        const auto lang = static_cast<loc::Language>(l);
        const char* name = loc::language_name(lang);
        assert(name != nullptr && std::strlen(name) > 0);

        for (size_t t = 0; t < loc::TEXT_COUNT; ++t) {
            const auto id = static_cast<loc::TextId>(t);
            const char* str = loc::text(lang, id);
            assert(str != nullptr && std::strlen(str) > 0);
        }
    }
}

void test_language_switching_and_kanji() {
    assert(std::strcmp(loc::text(loc::Language::English, loc::TextId::Play), "Play") == 0);
    assert(std::strcmp(loc::text(loc::Language::Romanian, loc::TextId::Play), "Joacă") == 0);
    assert(std::strcmp(loc::text(loc::Language::Japanese, loc::TextId::Play), "出撃") == 0);

    // Verify Japanese language label and title contain UTF-8 Kanji bytes
    assert(std::strcmp(loc::language_name(loc::Language::Japanese), "日本語") == 0);
    assert(std::strcmp(loc::text(loc::Language::Japanese, loc::TextId::GameTitle), "タワー防衛戦") == 0);
}

void test_out_of_bounds_safety() {
    assert(std::strcmp(loc::language_name(loc::Language::Count), "") == 0);
    assert(std::strcmp(loc::text(loc::Language::Count, loc::TextId::Play), "") == 0);
    assert(std::strcmp(loc::text(loc::Language::English, loc::TextId::Count), "") == 0);
}

}

int main() {
    test_all_entries_non_empty();
    test_language_switching_and_kanji();
    test_out_of_bounds_safety();

    std::cout << "All Localization tests passed!\n";
    return 0;
}
