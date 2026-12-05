#include "yaml/conversion.hpp"
#include <fstream>
#include <iterator>

namespace lapCore::mmYAML
{
    json ToJSON(std::string_view text) { return json::parse_yaml(text); }
    std::string FromJSON(const json& value) { return value.dump_yaml(); }
    json LoadJSON(const std::filesystem::path& input)
    {
        std::ifstream source(input,std::ios::binary);
        if(!source) throw std::runtime_error("Cannot read YAML: "+input.string());
        try { return ToJSON(std::string(std::istreambuf_iterator<char>(source),{})); }
        catch(const std::exception& e) { throw std::runtime_error("Invalid YAML in '"+input.string()+"': "+e.what()); }
    }
    void ExportJSON(const std::filesystem::path& input,const std::filesystem::path& output)
    {
        if(std::filesystem::exists(output) && std::filesystem::equivalent(input,output))
            throw std::runtime_error("Cannot overwrite source YAML: "+input.string());
        auto text=LoadJSON(input).dump();
        std::ofstream destination(output,std::ios::binary|std::ios::trunc);
        if(!destination) throw std::runtime_error("Cannot write JSON: "+output.string());
        destination<<text<<'\n'; destination.close();
        if(!destination) throw std::runtime_error("Failed writing JSON: "+output.string());
    }
}
