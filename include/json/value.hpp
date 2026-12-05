#pragma once

#include <cstdint>
#include <cmath>
#include <limits>
#include <initializer_list>
#include <istream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace lapCore
{
    // Owning, typed project value. RapidYAML handles wire formats; these
    // values preserve scalar types and deep-copy semantics for Middleman.
    template<class T> struct IsVector : std::false_type {};
    template<class T, class A> struct IsVector<std::vector<T, A>> : std::true_type {};

    class json
    {
    public:
        using exception = std::runtime_error;
        using Array = std::vector<json>;
        using ObjectMap = std::map<std::string, json, std::less<>>;
        using Storage = std::variant<std::nullptr_t, bool, std::int64_t,
                                     std::uint64_t, double, std::string, Array, ObjectMap>;
    private:
        Storage data_ = nullptr;
        [[noreturn]] static void bad_type() { throw exception("Unexpected project value type"); }
        template<class T> T& as() { if (auto* p = std::get_if<T>(&data_)) return *p; bad_type(); }
        template<class T> const T& as() const { if (auto* p = std::get_if<T>(&data_)) return *p; bad_type(); }
        template<class T, class U> static T checked_number(U v)
        {
            using L = std::numeric_limits<T>;
            if constexpr (std::is_integral_v<T>) {
                if constexpr (std::is_floating_point_v<U>) {
                    // The upper bound is exclusive, even when max() rounds up in double.
                    const U bound = std::ldexp(U(1), L::digits);
                    if (!std::isfinite(v) || std::trunc(v) != v ||
                        v >= bound || v < (L::is_signed ? -bound : U(0)))
                        throw exception("Numeric value outside integral range or fractional");
                } else if constexpr (std::is_signed_v<U>) {
                    if constexpr (L::is_signed) {
                        if (v < L::lowest() || v > L::max()) throw exception("Numeric value outside range");
                    } else if (v < 0 || static_cast<std::uint64_t>(v) > L::max())
                        throw exception("Numeric value outside range");
                } else if (v > static_cast<std::uint64_t>(L::max()))
                    throw exception("Numeric value outside range");
            } else {
                const long double wide = static_cast<long double>(v);
                if (!std::isfinite(wide) || wide < L::lowest() || wide > L::max())
                    throw exception("Numeric value outside floating range");
            }
            return static_cast<T>(v);
        }
    public:
        json() = default;
        json(const json&) = default;
        json(json&&) noexcept = default;
        // Copy before replacing: assignment from a descendant must not
        // destroy that descendant before the copy is complete.
        json& operator=(json other) noexcept { data_.swap(other.data_); return *this; }
        json(std::nullptr_t) {}
        json(bool value) : data_(value) {}
        template<class T> requires (std::is_integral_v<T> && !std::is_same_v<T, bool>)
        json(T value) { if constexpr (std::is_signed_v<T>) data_ = std::int64_t(value); else data_ = std::uint64_t(value); }
        template<class T> requires std::is_floating_point_v<T>
        json(T value) : data_(double(value)) {}
        json(const char* value) : data_(std::string(value)) {}
        json(std::string value) : data_(std::move(value)) {}
        json(std::string_view value) : data_(std::string(value)) {}
        json(Array value) : data_(std::move(value)) {}
        json(ObjectMap value) : data_(std::move(value)) {}
        template<class T, class A> json(const std::vector<T,A>& values) : data_(Array{})
        { for (const auto& v : values) as<Array>().emplace_back(v); }
        json(std::initializer_list<json> values);
        static json array() { return Array{}; }
        static json array(std::initializer_list<json> values) { return Array(values); }
        static json object() { return ObjectMap{}; }
        bool is_null() const { return std::holds_alternative<std::nullptr_t>(data_); }
        bool is_boolean() const { return std::holds_alternative<bool>(data_); }
        bool is_number_integer() const { return std::holds_alternative<std::int64_t>(data_) || is_number_unsigned(); }
        bool is_number_unsigned() const { return std::holds_alternative<std::uint64_t>(data_); }
        bool is_number_float() const { return std::holds_alternative<double>(data_); }
        bool is_number() const { return is_number_integer() || is_number_float(); }
        bool is_string() const { return std::holds_alternative<std::string>(data_); }
        bool is_array() const { return std::holds_alternative<Array>(data_); }
        bool is_object() const { return std::holds_alternative<ObjectMap>(data_); }
        std::size_t size() const;
        bool empty() const { return size() == 0; }
        bool contains(std::string_view key) const { return is_object() && as<ObjectMap>().find(key) != as<ObjectMap>().end(); }
        json& operator[](std::string_view key) { if (is_null()) data_ = ObjectMap{}; return as<ObjectMap>()[std::string(key)]; }
        const json& operator[](std::string_view key) const { return at(key); }
        json& at(std::string_view key) { auto& m=as<ObjectMap>(); auto i=m.find(key); if(i==m.end()) throw exception("Missing key: "+std::string(key)); return i->second; }
        const json& at(std::string_view key) const { const auto& m=as<ObjectMap>(); auto i=m.find(key); if(i==m.end()) throw exception("Missing key: "+std::string(key)); return i->second; }
        json& at(std::size_t i) { return as<Array>().at(i); }
        const json& at(std::size_t i) const { return as<Array>().at(i); }
        json& operator[](std::size_t i) { if(is_null()) data_=Array{}; auto& a=as<Array>(); if(i>=a.max_size()) throw exception("Array index outside range"); if(i>=a.size()) a.resize(i+1); return a[i]; }
        const json& operator[](std::size_t i) const { return at(i); }
        void push_back(json value) { if(is_null()) data_=Array{}; as<Array>().push_back(std::move(value)); }
        std::size_t erase(std::string_view key) { return as<ObjectMap>().erase(std::string(key)); }
        ObjectMap& items() { return as<ObjectMap>(); }
        const ObjectMap& items() const { return as<ObjectMap>(); }
        // Iteration over array entries, mapping values, or a single scalar.
        // Use items() when both keys and values are needed.
        template<bool Const> class Iterator
        {
            using Value = std::conditional_t<Const,const json,json>;
            using AI = std::conditional_t<Const,Array::const_iterator,Array::iterator>;
            using MI = std::conditional_t<Const,ObjectMap::const_iterator,ObjectMap::iterator>;
            std::variant<AI,MI,Value*> cursor_;
        public:
            Iterator(AI i) : cursor_(i) {}
            Iterator(MI i) : cursor_(i) {}
            Iterator(Value* i) : cursor_(i) {}
            Value& operator*() const
            {
                if(auto* i=std::get_if<AI>(&cursor_)) return **i;
                if(auto* i=std::get_if<MI>(&cursor_)) return (*i)->second;
                return *std::get<Value*>(cursor_);
            }
            Iterator& operator++()
            {
                if(auto* i=std::get_if<AI>(&cursor_)) ++*i;
                else if(auto* i=std::get_if<MI>(&cursor_)) ++*i;
                else cursor_=static_cast<Value*>(nullptr);
                return *this;
            }
            bool operator==(const Iterator& rhs) const { return cursor_==rhs.cursor_; }
        };
        Iterator<false> begin() { if(is_array()) return as<Array>().begin(); if(is_object()) return as<ObjectMap>().begin(); return is_null()?nullptr:this; }
        Iterator<false> end() { if(is_array()) return as<Array>().end(); if(is_object()) return as<ObjectMap>().end(); return static_cast<json*>(nullptr); }
        Iterator<true> begin() const { if(is_array()) return as<Array>().begin(); if(is_object()) return as<ObjectMap>().begin(); return is_null()?nullptr:this; }
        Iterator<true> end() const { if(is_array()) return as<Array>().end(); if(is_object()) return as<ObjectMap>().end(); return static_cast<const json*>(nullptr); }
        const Storage& storage() const { return data_; }
        template<class T> T get() const
        {
            if constexpr (std::is_same_v<T,json>) return *this;
            else if constexpr (std::is_same_v<T,std::string>) return as<std::string>();
            else if constexpr (std::is_same_v<T,bool>) return as<bool>();
            else if constexpr (std::is_arithmetic_v<T>)
            {
                if (auto* p=std::get_if<std::int64_t>(&data_)) return checked_number<T>(*p);
                if (auto* p=std::get_if<std::uint64_t>(&data_)) return checked_number<T>(*p);
                if (auto* p=std::get_if<double>(&data_)) return checked_number<T>(*p);
                bad_type();
            }
            else if constexpr (IsVector<T>::value)
            {
                T out; for(const auto& v : as<Array>()) out.push_back(v.template get<typename T::value_type>()); return out;
            }
            else static_assert(!sizeof(T), "Unsupported project value type");
        }
        template<class T> T value(std::string_view key, T fallback) const { return contains(key) ? at(key).template get<T>() : std::move(fallback); }
        std::string value(std::string_view key, const char* fallback) const { return value(key,std::string(fallback)); }
        void merge_patch(const json& patch);
        bool operator==(const json& rhs) const;
        static json parse(std::string_view text);
        static json parse(std::istream& input);
        static json parse_yaml(std::string_view text);
        // indent is retained for source compatibility; RapidYAML emits compact JSON.
        std::string dump(int indent = -1) const;
        std::string dump_yaml() const;
    };
}
