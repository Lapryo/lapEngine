#include "json/value.hpp"

namespace lapCore
{
    json::json(std::initializer_list<json> values)
    {
        bool mapping = true;
        for (const auto& v : values)
            if (!v.is_array() || v.size()!=2 || !v.at(0).is_string()) { mapping=false; break; }
        if (mapping)
        {
            data_=ObjectMap{};
            for (const auto& v : values) (*this)[v.at(0).get<std::string>()]=v.at(1);
        }
        else data_=Array(values);
    }
    std::size_t json::size() const
    {
        if (is_object()) return as<ObjectMap>().size();
        if (is_array()) return as<Array>().size();
        return is_null()?0:1;
    }
    bool json::operator==(const json& rhs) const
    {
        if (is_number() && rhs.is_number())
        {
            if (is_number_float() || rhs.is_number_float()) return get<long double>() == rhs.get<long double>();
            if (is_number_unsigned()==rhs.is_number_unsigned()) return data_==rhs.data_;
            const auto& s=is_number_unsigned()?rhs:*this;
            const auto& u=is_number_unsigned()?*this:rhs;
            return s.get<std::int64_t>()>=0 && s.get<std::uint64_t>()==u.get<std::uint64_t>();
        }
        return data_==rhs.data_;
    }
    void json::merge_patch(const json& patch)
    {
        const json stable = patch;
        const auto apply = [](auto&& self, json& target, const json& input) -> void {
            if (!input.is_object()) { target = input; return; }
            if (!target.is_object()) target = object();
            for (const auto& [key, value] : input.items()) {
                if (value.is_null()) target.erase(key);
                else self(self, target[key], value);
            }
        };
        apply(apply, *this, stable);
    }
}
