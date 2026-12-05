#include "test_support.hpp"
#include "json/value.hpp"
#include <limits>
using lapCore::json;
using namespace lap_test;
namespace {
void shape() {
    json v; CHECK(v.is_null()); v["a"][2]=7;
    CHECK(v.at("a").size()==3); CHECK(v.at("a").at(0).is_null());
    CHECK(v.at("a").at(2)==7); CHECK(json::array().is_array()); CHECK(json::object().is_object());
    throws([&]{ (void)v.at("missing"); }); throws([&]{ (void)v.at("a").at(3); });
    CHECK(v.value("missing",42)==42);
}
void copy() {
    json x={{"a",json::array({1,2,3})},{"b",{{"c",true}}}}; auto y=x;
    y["a"][1]=9; y["b"]["c"]=false;
    CHECK(x.at("a").at(1)==2); CHECK(x.at("b").at("c")==true);
    x=x.at("b"); CHECK(x.at("c")==true);
}
void patch() {
    json x={{"a",{{"x",1},{"y",2}}},{"b",json::array({1,2})},{"c",true}};
    x.merge_patch({{"a",{{"x",nullptr},{"z",3}}},{"b",json::array({4})},{"c",nullptr}});
    CHECK(x==json({{"a",{{"y",2},{"z",3}}},{"b",json::array({4})}}));
    x.merge_patch(3); CHECK(x==3); x.merge_patch({{"a",1}}); CHECK(x.is_object());
}
void types() {
    CHECK(json(true).is_boolean()); CHECK(!json(true).is_number()); CHECK(json("true").is_string());
    CHECK(json(1.0).is_number_float()); CHECK(json(1u).is_number_unsigned());
    CHECK(json(-1)!=json(std::numeric_limits<std::uint64_t>::max())); CHECK(json(4)==json(4u));
    throws([]{ (void)json("42").get<int>(); }); throws([]{ (void)json(1).get<bool>(); });
    CHECK(json(std::vector<int>{1,2}).get<std::vector<int>>()==std::vector<int>({1,2}));
}
void iter() {
    json x=json::array({1,2,3}); int sum=0; for(auto& v:x){sum+=v.get<int>(); v=0;} CHECK(sum==6); CHECK(x==json::array({0,0,0}));
    const json obj={{"a",4},{"b",5}}; sum=0; for(const auto& v:obj)sum+=v.get<int>(); CHECK(sum==9);
    json n; CHECK(n.begin()==n.end()); json s=7; int count=0; for(auto& v:s){CHECK(v==7); ++count;} CHECK(count==1);
}
// Regression expectations: narrowing outside representable bounds must throw.
void narrow_unsigned() { throws([]{ (void)json(-1).get<unsigned>(); }); }
void narrow_color() { throws([]{ (void)json(256).get<unsigned char>(); }); }
void narrow_signed() { throws([]{ (void)json(std::numeric_limits<std::uint64_t>::max()).get<int>(); }); }
// Applying a merge patch to itself must not invalidate the input traversal.
void numeric_boundaries() {
    CHECK(json(255).get<unsigned char>()==255);
    CHECK(json(-128).get<signed char>()==-128);
    CHECK(json(42.0).get<int>()==42);
    throws([]{ (void)json(1.5).get<int>(); });
    throws([]{ (void)json(-0.5).get<unsigned>(); });
    throws([]{ (void)json(0x1p63).get<std::int64_t>(); });
    throws([]{ (void)json(0x1p64).get<std::uint64_t>(); });
    throws([]{ (void)json(std::numeric_limits<double>::infinity()).get<int>(); });
    throws([]{ (void)json(std::numeric_limits<double>::max()).get<float>(); });
    CHECK(json(std::numeric_limits<std::uint64_t>::max()).get<std::uint64_t>()==std::numeric_limits<std::uint64_t>::max());
}
void huge_index() { json a=json::array(); throws([&]{ (void)a[std::numeric_limits<std::size_t>::max()]; }); CHECK(a.empty()); }
void nested_patch() { json x={{"a",{{"a",nullptr},{"b",2}}}}; x.merge_patch(x.at("a")); CHECK(x==json({{"b",2}})); }
void alias_patch() { json x={{"a",nullptr},{"b",2}}; x.merge_patch(x); CHECK(x==json({{"b",2}})); }
}
int main(int argc,char** argv) { return run(argc,argv,{{"shape",shape},{"copy",copy},{"patch",patch},{"types",types},{"iter",iter},{"narrow_unsigned",narrow_unsigned},{"narrow_color",narrow_color},{"narrow_signed",narrow_signed},{"alias_patch",alias_patch},{"numeric_boundaries",numeric_boundaries},{"huge_index",huge_index},{"nested_patch",nested_patch}}); }
