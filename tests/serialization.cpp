#include "json/value.hpp"
#include <stdexcept>
#include <limits>

using lapCore::json;
void require(bool value, const char* reason)
{
    if (!value) throw std::runtime_error(reason);
}
int main()
{
    const json original = {
        {"text", "MATCHUP:"}, {"quoted", "\"MATCHUP:\""},
        {"boolean-string", "true"}, {"integer-string", "42"},
        {"empty-string", ""}, {"boolean", true}, {"null", nullptr},
        {"integer", -8}, {"float", 1.0}, {"unsigned", std::numeric_limits<std::uint64_t>::max()},
        {"array", json::array({1, "2", false})}, {"empty-map", json::object()},
        {"empty-array", json::array()}, {"multiline", "Hello\nWorld"}, {"42", "key"}
    };
    const auto parsed = json::parse(original.dump());
    require(parsed == original, "JSON round trip failed");
    require(parsed.at("float").is_number_float(), "JSON float became integer");
    require(parsed.at("unsigned").get<std::uint64_t>() == std::numeric_limits<std::uint64_t>::max(), "Unsigned precision lost");
    const auto fromYaml = json::parse_yaml(original.dump_yaml());
    require(fromYaml == original, "YAML round trip failed");
    require(fromYaml.at("float").is_number_float(), "YAML float became integer");
    require(json::parse_yaml("text: 'MATCHUP:'\n").at("text") == "MATCHUP:", "Trailing colon changed");
    require(json::parse_yaml("text: 'true'\nflag: true\n").at("text").is_string(), "Quoted boolean changed type");
    json base = {{"nested", {{"keep", 1}, {"remove", 2}}}, {"array", json::array({1, 2})}};
    const auto snapshot = base;
    base.merge_patch({{"nested", {{"remove", nullptr}, {"add", 3}}}, {"array", json::array({5})}});
    require(base.at("nested").at("keep") == 1 && !base.at("nested").contains("remove"), "Merge patch lost nested fields");
    require(base.at("array").size() == 1 && snapshot.at("array").size() == 2, "Array replacement or deep copy failed");
    json self = {{"child", {{"x", 1}}}};
    self = self.at("child");
    require(self.at("x") == 1, "Assignment from descendant failed");
    for (auto bad : {"[not closed", "{\"x\": invalid}"})
    {
        bool threw = false;
        try { (void)json::parse(bad); } catch (const std::exception&) { threw = true; }
        require(threw, "Invalid JSON accepted");
    }
}
