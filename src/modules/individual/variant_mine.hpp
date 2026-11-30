#pragma once

// ВАРИАНТ 43. Система сортировки данных методом последовательного обмена
//             (пузырьковая сортировка с подсчётом итераций и обменов).
//
// Входные параметры (JSON):
//   source_array   (массив целых) — от 1 до 1000 элементов, значения [-10^9; 10^9]
//                                   (допустимо имя поля «исходный_массив»)
//   sort_direction (строка, необязательный) — "возрастание" (по умолчанию) или "убывание"
//                                   (допустимы также "ascending"/"descending", "asc"/"desc";
//                                    допустимо имя поля «направление_сортировки»)
//
// Выходные параметры (JSON):
//   sorted_array     — строка "Отсортированный массив: 1,2,5,8,9"
//   iterations_count — строка "Итераций: X"
//   swaps_count      — строка "Обменов: Y"
//   passes           — состояние массива после каждого прохода (визуализация;
//                      заполняется только для массивов до 20 элементов)
//
// Контрольный пример:
//   Вход:  {"source_array":[5,2,8,1,9]}
//   Выход: sorted_array = "Отсортированный массив: 1,2,5,8,9",
//          iterations_count = "Итераций: 4", swaps_count = "Обменов: 4"
//   (число обменов пузырьковой сортировки равно числу инверсий массива)
//
// ВАЖНО: namespace должен называться TaskVariant — так работает task.hpp.
// Зависимости: только стандартная библиотека C++17.

#include <string>
#include <vector>
#include <cstdlib>
#include <cctype>
#include <utility>
#include "../../json.hpp"

namespace TaskVariant {

    // Константы модуля.
    inline constexpr std::size_t MIN_SIZE       = 1;
    inline constexpr std::size_t MAX_SIZE       = 1000;
    inline constexpr long long   MIN_VALUE      = -1000000000LL;
    inline constexpr long long   MAX_VALUE      =  1000000000LL;
    inline constexpr std::size_t MAX_TRACE_SIZE = 20;   // визуализация только для малых массивов
    inline constexpr long long   HUGE_VALUE_LL  = 4000000000000000000LL; // «слишком большое» число

    // Структура входных данных. Соответствует полям JSON-запроса.
    // Поле parse_error заполняет parse(), если тело запроса разобрать нельзя
    // (нет поля, значение не массив целых чисел и т.п.). validate() выдаёт
    // эту ошибку первой — так «неполные» и «неверные» данные не доходят до расчёта.
    struct Input {
        std::vector<long long> source_array;           // исходный массив
        std::string            sort_direction;         // направление ("" — не задано)
        bool                   has_direction = false;  // поле направления присутствует
        std::string            parse_error;            // "" — разбор успешен
    };

    // Структура выходных данных.
    struct Output {
        std::vector<long long>              sorted_array;      // результат
        int                                 iterations_count = 0;  // внешние проходы
        int                                 swaps_count      = 0;  // обмены
        std::vector<std::vector<long long>> passes;            // состояние после каждого прохода
    };

    enum class Direction { Ascending, Descending };

    // Преобразует текст направления в Direction. Возвращает false, если текст неизвестен.
    inline bool direction_of(const std::string& s, Direction& d) {
        if (s == "возрастание" || s == "ascending" || s == "asc") { d = Direction::Ascending;  return true; }
        if (s == "убывание"    || s == "descending" || s == "desc") { d = Direction::Descending; return true; }
        return false;
    }

    // Нужно ли поменять местами соседние элементы a и b (a стоит левее).
    inline bool out_of_order(long long a, long long b, Direction d) {
        return d == Direction::Ascending ? a > b : a < b;
    }

    // Основные расчёты: пузырьковая сортировка с подсчётом итераций и обменов.
    // Данные уже прошли validate().
    inline Output calculate(const Input& in) {
        Output out;
        out.sorted_array = in.source_array;
        std::vector<long long>& a = out.sorted_array;
        const std::size_t n = a.size();

        Direction dir = Direction::Ascending;
        if (in.has_direction) direction_of(in.sort_direction, dir);

        // Условия записаны как pass + 1 < n (а не pass < n - 1): для беззнаковых
        // индексов это исключает переполнение при n = 0.
        for (std::size_t pass = 0; pass + 1 < n; ++pass) {
            bool swapped = false;
            ++out.iterations_count;
            for (std::size_t j = 0; j + 1 < n - pass; ++j) {
                if (out_of_order(a[j], a[j + 1], dir)) {
                    std::swap(a[j], a[j + 1]);
                    ++out.swaps_count;
                    swapped = true;
                }
            }
            if (n <= MAX_TRACE_SIZE) out.passes.push_back(a);   // визуализация
            if (!swapped) break;                                // ранняя остановка
        }
        return out;
    }

    // Проверка входных данных. Возвращает "" если всё ок, иначе — текст ошибки.
    // Все ограничения проверяются ДО расчёта.
    inline std::string validate(const Input& in) {
        // 1. Ошибки разбора JSON (нет поля, не массив, не целое число и т.п.)
        if (!in.parse_error.empty())
            return in.parse_error;

        // 2. Ограничения варианта
        if (in.source_array.size() < MIN_SIZE || in.source_array.size() > MAX_SIZE)
            return "source_array must contain from 1 to 1000 elements";
        for (std::size_t i = 0; i < in.source_array.size(); ++i) {
            long long v = in.source_array[i];
            if (v < MIN_VALUE || v > MAX_VALUE)
                return "source_array[" + std::to_string(i) + "] must be in [-1000000000, 1000000000]";
        }
        if (in.has_direction) {
            Direction d;
            if (!direction_of(in.sort_direction, d))
                return "sort_direction must be \"возрастание\" or \"убывание\"";
        }
        return "";
    }

    // Разбор JSON-тела запроса в Input.
    namespace detail {

        inline bool is_ws(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }

        inline void skip_ws(const std::string& s, std::size_t& p) {
            while (p < s.size() && is_ws(s[p])) ++p;
        }

        // Ищет ключ (основное имя или русский синоним), ставит p на значение
        // после двоеточия. Возвращает false, если ключа нет.
        inline bool find_value(const std::string& body, const std::string& key,
                               const std::string& alias, std::size_t& p) {
            for (const std::string* k : { &key, &alias }) {
                const std::string quoted = "\"" + *k + "\"";
                std::size_t q = body.find(quoted);
                if (q == std::string::npos) continue;
                q += quoted.size();
                skip_ws(body, q);
                if (q >= body.size() || body[q] != ':') continue;
                ++q;
                skip_ws(body, q);
                p = q;
                return true;
            }
            return false;
        }

        enum class ArrRead { Ok, Missing, NotArray };

        // Читает массив целых чисел вида [1, -2, 3]. Дробные числа, экспоненты,
        // строки и вложенные массивы считаются ошибкой.
        inline ArrRead read_int_array(const std::string& body, std::vector<long long>& out) {
            std::size_t p = 0;
            if (!find_value(body, "source_array", "исходный_массив", p)) return ArrRead::Missing;
            if (p >= body.size() || body[p] != '[') return ArrRead::NotArray;
            ++p;
            skip_ws(body, p);
            if (p < body.size() && body[p] == ']') return ArrRead::Ok;      // пустой массив

            while (true) {
                skip_ws(body, p);
                std::size_t start = p;
                if (p < body.size() && body[p] == '-') ++p;
                std::size_t digits_from = p;
                while (p < body.size() && body[p] >= '0' && body[p] <= '9') ++p;
                std::size_t digits = p - digits_from;
                if (digits == 0) return ArrRead::NotArray;
                // после числа допустимы только пробелы, ',' или ']' (запрещены '.', 'e', буквы)
                if (p < body.size() && !is_ws(body[p]) && body[p] != ',' && body[p] != ']')
                    return ArrRead::NotArray;

                bool neg = body[start] == '-';
                long long v;
                if (digits > 15) v = neg ? -HUGE_VALUE_LL : HUGE_VALUE_LL;   // заведомо вне диапазона
                else v = std::strtoll(body.substr(start, p - start).c_str(), nullptr, 10);
                out.push_back(v);

                skip_ws(body, p);
                if (p >= body.size()) return ArrRead::NotArray;
                if (body[p] == ',') { ++p; continue; }
                if (body[p] == ']') return ArrRead::Ok;
                return ArrRead::NotArray;
            }
        }

        // Добавляет кодовую точку в строку в UTF-8.
        inline void append_utf8(std::string& s, unsigned cp) {
            if (cp < 0x80) s += static_cast<char>(cp);
            else if (cp < 0x800) {
                s += static_cast<char>(0xC0 | (cp >> 6));
                s += static_cast<char>(0x80 | (cp & 0x3F));
            } else {
                s += static_cast<char>(0xE0 | (cp >> 12));
                s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                s += static_cast<char>(0x80 | (cp & 0x3F));
            }
        }

        enum class StrRead { Ok, Missing, NotString };

        // Читает строковое значение; поддерживает escape-последовательности JSON
        // (в том числе \uXXXX, которыми многие клиенты кодируют кириллицу).
        // Значение null считается отсутствием поля.
        inline StrRead read_string(const std::string& body, std::string& out) {
            std::size_t p = 0;
            if (!find_value(body, "sort_direction", "направление_сортировки", p)) return StrRead::Missing;
            if (body.compare(p, 4, "null") == 0) return StrRead::Missing;
            if (p >= body.size() || body[p] != '"') return StrRead::NotString;
            ++p;
            out.clear();
            while (p < body.size() && body[p] != '"') {
                char c = body[p];
                if (c != '\\') { out += c; ++p; continue; }
                if (++p >= body.size()) return StrRead::NotString;
                switch (body[p]) {
                    case '"':  out += '"';  break;
                    case '\\': out += '\\'; break;
                    case '/':  out += '/';  break;
                    case 'b':  out += '\b'; break;
                    case 'f':  out += '\f'; break;
                    case 'n':  out += '\n'; break;
                    case 'r':  out += '\r'; break;
                    case 't':  out += '\t'; break;
                    case 'u': {
                        if (p + 4 >= body.size()) return StrRead::NotString;
                        unsigned cp = 0;
                        for (int k = 1; k <= 4; ++k) {
                            char h = body[p + k];
                            cp <<= 4;
                            if (h >= '0' && h <= '9') cp |= h - '0';
                            else if (h >= 'a' && h <= 'f') cp |= h - 'a' + 10;
                            else if (h >= 'A' && h <= 'F') cp |= h - 'A' + 10;
                            else return StrRead::NotString;
                        }
                        append_utf8(out, cp);
                        p += 4;
                        break;
                    }
                    default: return StrRead::NotString;
                }
                ++p;
            }
            if (p >= body.size()) return StrRead::NotString;   // нет закрывающей кавычки
            return StrRead::Ok;
        }
    }

    inline Input parse(const std::string& body) {
        Input in{};

        // Тело должно быть JSON-объектом
        std::size_t first = body.find_first_not_of(" \t\r\n");
        std::size_t last  = body.find_last_not_of(" \t\r\n");
        if (first == std::string::npos || body[first] != '{' || body[last] != '}') {
            in.parse_error = "request body must be a JSON object";
            return in;
        }

        auto ar = detail::read_int_array(body, in.source_array);
        if (ar == detail::ArrRead::Missing)  { in.parse_error = "missing field: source_array"; return in; }
        if (ar == detail::ArrRead::NotArray) { in.parse_error = "source_array must be an array of integers"; return in; }

        auto sr = detail::read_string(body, in.sort_direction);
        if (sr == detail::StrRead::Ok)        in.has_direction = true;
        if (sr == detail::StrRead::NotString) in.parse_error = "sort_direction must be a string";
        return in;
    }

    // Формирование JSON-ответа из Output.
    inline std::string join(const std::vector<long long>& v, const char* sep) {
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (i) s += sep;
            s += std::to_string(v[i]);
        }
        return s;
    }

    inline std::string to_json(const Output& out) {
        std::string passes = "[";
        for (std::size_t i = 0; i < out.passes.size(); ++i) {
            if (i) passes += ",";
            passes += "[" + join(out.passes[i], ",") + "]";
        }
        passes += "]";

        JObj o;
        o.str("sorted_array",     "Отсортированный массив: " + join(out.sorted_array, ","));
        o.str("iterations_count", "Итераций: " + std::to_string(out.iterations_count));
        o.str("swaps_count",      "Обменов: "  + std::to_string(out.swaps_count));
        o.raw("passes", passes);
        return o.str();
    }

} // namespace TaskVariant
