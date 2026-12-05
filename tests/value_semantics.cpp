#include "json/value.hpp"
#include <stdexcept>
using lapCore::json;

void require(bool value)
{
    if (!value) throw std::runtime_error("Typed value semantics failed");
}

int main()
{
    json value = {{"text", "MATCHUP:"}, {"vec", std::vector<float>{1, 2}},
                  {"obj", {{"a", true}, {"b", -1}}}};
    require(value.at("text") == "MATCHUP:");
    require(value.at("vec").at(0).get<float>() == 1.f);
    require(value.at("obj").at("a").get<bool>());
    require(value.value("missing", "fallback") == "fallback");
    require(value.at("vec").get<std::vector<float>>().size() == 2);
    require(json(4u) == json(4));
    const auto copy = value;
    value.merge_patch({{"obj", {{"a", nullptr}, {"c", 3}}}});
    require(!value.at("obj").contains("a") && copy.at("obj").contains("a"));
    require(value.at("obj").at("c") == 3);
    value = value.at("obj");
    require(value.at("c") == 3);
    json array = json::array({1, 2});
    for (auto& entry : array) entry = entry.get<int>() + 1;
    require(array.at(1) == 3);
    int count = 0;
    for (const auto& entry : value) { (void)entry; ++count; }
    require(count == 2);
    require(json().begin() == json().end());
}
