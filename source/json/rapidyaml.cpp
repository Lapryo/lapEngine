#include "json/value.hpp"
#include <ryml.hpp>
#include <ryml_std.hpp>
#include <charconv>
#include <cmath>
#include <limits>
#include <sstream>
#include <iterator>
#include <regex>
#include <locale>
#include <iomanip>

namespace lapCore
{
    namespace
    {
        std::string str(ryml::csubstr s) { return s.len ? std::string(s.str,s.len) : std::string{}; }
        ryml::csubstr sub(std::string_view s) { return {s.data(),s.size()}; }
        // JSON-compatible YAML core scalars, including decimal, octal and hex.
        json scalar(std::string text, bool quoted, bool yaml)
        {
            if (quoted) return text;
            if (text=="null" || (yaml && (text.empty() || text=="~" || text=="Null" || text=="NULL"))) return nullptr;
            if (text=="true" || (yaml && (text=="True" || text=="TRUE"))) return true;
            if (text=="false" || (yaml && (text=="False" || text=="FALSE"))) return false;
            static const std::regex ji(R"(-?(0|[1-9][0-9]*))");
            static const std::regex yi(R"([+-]?[0-9]+)");
            static const std::regex jf(R"(-?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?)");
            static const std::regex yf(R"([+-]?([0-9]+(\.[0-9]*)?|\.[0-9]+)([eE][+-]?[0-9]+)?)");
            static const std::regex hex(R"(0x[0-9a-fA-F]+)");
            static const std::regex oct(R"(0o[0-7]+)");
            int base=10;
            if (yaml && std::regex_match(text,hex)) base=16;
            if (yaml && std::regex_match(text,oct)) base=8;
            if (base!=10 || std::regex_match(text,yaml?yi:ji))
            {
                auto s=std::string_view(text);
                if (base!=10) s.remove_prefix(2);
                if (s.front()=='+') s.remove_prefix(1);
                if (s.front()=='-')
                {
                    std::int64_t v{}; auto r=std::from_chars(s.data(),s.data()+s.size(),v,base);
                    if(r.ec==std::errc{} && r.ptr==s.data()+s.size()) return v;
                }
                else
                {
                    std::uint64_t v{}; auto r=std::from_chars(s.data(),s.data()+s.size(),v,base);
                    if(r.ec==std::errc{} && r.ptr==s.data()+s.size()) return v;
                }
                throw json::exception("Integer outside supported 64-bit range: "+text);
            }
            if (std::regex_match(text,yaml?yf:jf))
            {
                auto s=std::string_view(text); if(s.front()=='+') s.remove_prefix(1);
                double v{}; std::istringstream in{std::string(s)};
                in.imbue(std::locale::classic());
                in >> std::noskipws >> v;
                if(in && in.eof() && std::isfinite(v)) return v;
                throw json::exception("Invalid or non-finite number: "+text);
            }
            if (yaml)
            {
                static const std::regex nonfinite(R"([+-]?\.(inf|Inf|INF|nan|NaN|NAN))");
                if (std::regex_match(text,nonfinite)) throw json::exception("Non-finite YAML number");
                return text;
            }
            throw json::exception("Invalid JSON scalar: "+text);
        }
        json read(const ryml::Tree& tree, ryml::id_type id, bool yaml, unsigned depth, std::size_t& remaining)
        {
            if(depth>256 || remaining==0) throw json::exception("Project nesting/size limit exceeded");
            --remaining;
            auto t=tree.type(id);
            if(t.has_key_tag() || t.has_val_tag() || t.has_key_anchor() || t.has_val_anchor() || t.is_key_ref() || t.is_val_ref())
                throw json::exception("YAML tags, anchors and aliases are not supported in project data");
            if(tree.is_map(id))
            {
                auto out=json::object();
                for(auto c=tree.first_child(id);c!=ryml::NONE;c=tree.next_sibling(c))
                {
                    auto key=str(tree.key(c));
                    if(yaml && !scalar(key,tree.type(c).is_key_quoted(),true).is_string()) throw json::exception("YAML mapping keys must be strings");
                    if(out.contains(key)) throw json::exception("Duplicate mapping key: "+key);
                    out[key]=read(tree,c,yaml,depth+1,remaining);
                }
                return out;
            }
            if(tree.is_seq(id))
            {
                auto out=json::array();
                for(auto c=tree.first_child(id);c!=ryml::NONE;c=tree.next_sibling(c)) out.push_back(read(tree,c,yaml,depth+1,remaining));
                return out;
            }
            if(tree.has_val(id)) return scalar(str(tree.val(id)),t.is_val_quoted() || t.is_val_literal() || t.is_val_folded(),yaml);
            if(yaml) return nullptr;
            throw json::exception("Empty JSON document");
        }
        json parse_document(std::string_view text,bool yaml)
        {
            try
            {
                if(text.find_first_not_of(" \t\r\n")==std::string_view::npos) throw json::exception("Empty document");
                auto tree=yaml?ryml::parse_in_arena(sub(text)):ryml::parse_json_in_arena(sub(text));
                if(tree.empty()) throw json::exception("Empty document");
                auto id=tree.root_id();
                if(tree.is_stream(id))
                {
                    if(!yaml || tree.num_children(id)!=1) throw json::exception("Expected exactly one document");
                    id=tree.first_child(id);
                }
                std::size_t remaining=1000000;
                return read(tree,id,yaml,0,remaining);
            }
            catch(const ryml::ExceptionBasic& e) { throw json::exception(e.what()); }
        }
        std::string scalar_text(const json& value)
        {
            if(value.is_string()) return value.get<std::string>();
            if(value.is_null()) return "null";
            if(value.is_boolean()) return value.get<bool>()?"true":"false";
            char buf[128]; std::to_chars_result r;
            if(value.is_number_float())
            {
                const auto v=value.get<double>();
                if(!std::isfinite(v)) throw json::exception("Non-finite number");
                std::ostringstream stream;
                stream.imbue(std::locale::classic());
                stream << std::setprecision(std::numeric_limits<double>::max_digits10) << v;
                std::string out=stream.str();
                if(out.find_first_of(".eE")==std::string::npos) out += ".0";
                return out;
            }
            if(value.is_number_unsigned()) r=std::to_chars(buf,buf+sizeof(buf),value.get<std::uint64_t>());
            else r=std::to_chars(buf,buf+sizeof(buf),value.get<std::int64_t>());
            if(r.ec!=std::errc{}) throw json::exception("Cannot serialize integer");
            return {buf,r.ptr};
        }
        std::size_t arena_size(const json& value)
        {
            if(value.is_array()) { std::size_t n=0; for(auto& v:value) n+=arena_size(v); return n; }
            if(value.is_object()) { std::size_t n=0; for(auto& [k,v]:value.items()) n+=k.size()+1+arena_size(v); return n; }
            return scalar_text(value).size()+1;
        }
        void write(ryml::Tree& tree,ryml::id_type id,const json& value,const std::string* key=nullptr)
        {
            // Reserve the arena before recursion: neither the key nor the
            // value view can be invalidated by a subsequent arena append.
            ryml::csubstr k;
            if(key) k=tree.copy_to_arena(sub(*key));
            if(value.is_object())
            {
                if(key) tree.to_map(id,k,ryml::KEY_DQUO); else tree.to_map(id);
                for(auto& [name,v]:value.items()) write(tree,tree.append_child(id),v,&name);
            }
            else if(value.is_array())
            {
                if(key) tree.to_seq(id,k,ryml::KEY_DQUO); else tree.to_seq(id);
                for(auto& v:value) write(tree,tree.append_child(id),v);
            }
            else
            {
                auto s=scalar_text(value);
                auto v=tree.copy_to_arena(sub(s));
                const auto flags=value.is_string()?ryml::VAL_DQUO:ryml::VAL_PLAIN;
                if(key) tree.to_keyval(id,k,v,flags|ryml::KEY_DQUO); else tree.to_val(id,v,flags);
            }
        }
        std::string emit(const json& value,bool yaml)
        {
            ryml::Tree tree;
            tree.reserve_arena(arena_size(value)+1);
            write(tree,tree.root_id(),value);
            try { return yaml?ryml::emitrs_yaml<std::string>(tree):ryml::emitrs_json<std::string>(tree); }
            catch(const ryml::ExceptionBasic& e) { throw json::exception(e.what()); }
        }
    }
    json json::parse(std::string_view text) { return parse_document(text,false); }
    json json::parse(std::istream& input) { return parse(std::string(std::istreambuf_iterator<char>(input),{})); }
    json json::parse_yaml(std::string_view text) { return parse_document(text,true); }
    std::string json::dump(int) const { return emit(*this,false); }
    std::string json::dump_yaml() const { return emit(*this,true); }
}
