#include <iostream>
#include <string>
#include <vector>
#include "src/modules/individual/variant_mine.hpp"

using namespace TaskVariant;

int passed = 0;
int failed = 0;

void test(const std::string& name, bool result) {
    if (result) {
        std::cout << "[OK] " << name << "\n";
        ++passed;
    }
    else {
        std::cout << "[FAIL] " << name << "\n";
        ++failed;
    }
}

int main() {
    // 1. Сортировка по возрастанию
    auto a = parse(R"({"source_array":[5,2,8,1,9]})");
    auto r = calculate(a);
    test("Ascending sort",
        r.sorted_array == std::vector<long long>{1, 2, 5, 8, 9});

    // 2. Сортировка по убыванию
    a = parse(R"({"source_array":[5,2,8,1,9],"sort_direction":"descending"})");
    r = calculate(a);
    test("Descending sort",
        r.sorted_array == std::vector<long long>{9, 8, 5, 2, 1});

    // 3. Уже отсортированный массив
    a = parse(R"({"source_array":[1,2,3]})");
    r = calculate(a);
    test("Already sorted array",
        r.sorted_array == std::vector<long long>{1, 2, 3}
    && r.iterations_count == 1);

    // 4. Обратный порядок
    a = parse(R"({"source_array":[3,2,1]})");
    r = calculate(a);
    test("Reverse order",
        r.sorted_array == std::vector<long long>{1, 2, 3}
    && r.swaps_count == 3);

    // 5. Один элемент
    a = parse(R"({"source_array":[42]})");
    r = calculate(a);
    test("Single element",
        r.sorted_array == std::vector<long long>{42}
    && r.iterations_count == 0);

    // 6. Повторяющиеся числа
    a = parse(R"({"source_array":[3,1,3,1]})");
    r = calculate(a);
    test("Duplicate elements",
        r.sorted_array == std::vector<long long>{1, 1, 3, 3});

    // 7. Отрицательные числа
    a = parse(R"({"source_array":[-3,-1,-2]})");
    r = calculate(a);
    test("Negative numbers",
        r.sorted_array == std::vector<long long>{-3, -2, -1});

    // 8. Все числа одинаковые
    a = parse(R"({"source_array":[7,7,7]})");
    r = calculate(a);
    test("All elements equal",
        r.swaps_count == 0 && r.iterations_count == 1);

    // 9. Пустой массив
    a = parse(R"({"source_array":[]})");
    test("Empty array rejected", !validate(a).empty());

    // 10. Отсутствует исходный массив
    a = parse(R"({"sort_direction":"ascending"})");
    test("Missing source array", !validate(a).empty());

    // 11. Вместо массива передано число
    a = parse(R"({"source_array":123})");
    test("Non-array input", !validate(a).empty());

    // 12. Дробные числа
    a = parse(R"({"source_array":[1,2.5,3]})");
    test("Fractional numbers rejected", !validate(a).empty());

    // 13. Неверное направление
    a = parse(R"({"source_array":[1,2],"sort_direction":"sideways"})");
    test("Invalid direction rejected", !validate(a).empty());

    // 14. Минимальное допустимое значение
    a = parse(R"({"source_array":[-1000000000,0]})");
    test("Minimum boundary accepted", validate(a).empty());

    // 15. Максимальное допустимое значение
    a = parse(R"({"source_array":[1000000000,0]})");
    test("Maximum boundary accepted", validate(a).empty());

    // 16. Значение ниже допустимого диапазона
    a = parse(R"({"source_array":[-1000000001]})");
    test("Below minimum rejected", !validate(a).empty());

    // 17. Значение выше допустимого диапазона
    a = parse(R"({"source_array":[1000000001]})");
    test("Above maximum rejected", !validate(a).empty());

    // 18. Максимальный допустимый размер
    std::string json = R"({"source_array":[)";
    for (int i = 0; i < 1000; ++i) {
        if (i) json += ",";
        json += std::to_string(i);
    }
    json += "]}";
    a = parse(json);
    test("1000 elements accepted", validate(a).empty());

    // 19. Превышение максимального размера
    json = R"({"source_array":[)";
    for (int i = 0; i < 1001; ++i) {
        if (i) json += ",";
        json += std::to_string(i);
    }
    json += "]}";
    a = parse(json);
    test("1001 elements rejected", !validate(a).empty());

    // 20. Русские названия полей
        a = parse(R"({"исходный_массив":[1,3,2],"направление_сортировки":"descending"})");
    r = calculate(a);
    test("Russian field aliases",
        validate(a).empty()
        && r.sorted_array == std::vector<long long>{3, 2, 1});

    std::cout << "\n============================\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "============================\n";

    return failed == 0 ? 0 : 1;
}