#pragma once
#include <bit>
#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string_view>
#include "persistence/SnapshotFields.hpp"

namespace dw::snapshot {
inline constexpr size_t MaxBytes=24*1024*1024;
inline void require(bool ok,const char *message="Invalid expedition snapshot") {
    if(!ok)throw std::runtime_error(message);
}
// Explicit values, never object memory/padding/pointers. Integers use eight
// little-endian bytes; IEEE floats retain their exact bits. No RNG is consumed.
struct Writer {
    std::string bytes;
    // A generated canyon's immutable mesh and samples are reconstructed
    // from its generation inputs. Other terrain retains the legacy format.
    bool regenerateCanyon=false;
    void value(const std::shared_ptr<CanyonTerrain> &v) {
        const bool present=v && !regenerateCanyon;
        value(present);
        if(present)value(*v);
    }
    template<class... T> void operator()(const T &...v) { (value(v),...); }
    void integer(uint64_t v) { for(int i=0;i<8;++i)bytes.push_back(char(v>>(i*8)));require(bytes.size()<=MaxBytes); }
    template<class T> void value(const T &v) {
        if constexpr(std::is_enum_v<T>)integer(uint64_t(v));
        else if constexpr(std::is_integral_v<T>)integer(uint64_t(v));
        else if constexpr(std::is_same_v<T,float>)integer(std::bit_cast<uint32_t>(v));
        else if constexpr(std::is_same_v<T,double>)integer(std::bit_cast<uint64_t>(v));
        else SnapshotAccess::fields(*this,v);
    }
    void value(const std::string &s) {integer(s.size());bytes+=s;require(bytes.size()<=MaxBytes);}
    template<class A,class B> void value(const std::pair<A,B> &v){(*this)(v.first,v.second);}
    template<class T,size_t N> void value(const std::array<T,N> &v){for(const auto &x:v)value(x);}
    template<class T> void value(const std::vector<T> &v){integer(v.size());for(const auto &x:v)value(x);}
    template<class T> void value(const std::deque<T> &v){integer(v.size());for(const auto &x:v)value(x);}
    template<class T> void value(const std::set<T> &v){integer(v.size());for(const auto &x:v)value(x);}
    template<class K,class V> void value(const std::unordered_map<K,V> &v){
        // Canonical order also makes round-trip/continued-state comparisons exact.
        std::vector<K> keys;for(const auto &p:v)keys.push_back(p.first);
        std::sort(keys.begin(),keys.end());integer(keys.size());for(const auto &k:keys)(*this)(k,v.at(k));
    }
    template<class T> void value(const std::optional<T> &v){value(bool(v));if(v)value(*v);}
    template<class T> void value(const std::shared_ptr<T> &v){value(bool(v));if(v)value(*v);}
};
struct Reader {
    std::string_view bytes;
    size_t offset=0,allocation=0;
    explicit Reader(std::string_view data):bytes(data){require(data.size()<=MaxBytes);}
    template<class... T> void operator()(T &...v) { (value(v),...); }
    uint64_t integer(){require(bytes.size()-offset>=8);uint64_t v=0;for(int i=0;i<8;++i)v|=uint64_t(uint8_t(bytes[offset++]))<<(i*8);return v;}
    size_t count(size_t size){auto n=integer();require(n<=1000000 && n<=bytes.size()-offset);require(size<=128*1024*1024 && n<=(128*1024*1024-allocation)/std::max(size_t(1),size));allocation+=size_t(n)*size;return size_t(n);}
    template<class T> void value(T &v){
        if constexpr(std::is_enum_v<T>){std::underlying_type_t<T> raw{};value(raw);v=T(raw);}
        else if constexpr(std::is_same_v<T,bool>){auto raw=integer();require(raw<=1);v=bool(raw);}
        else if constexpr(std::is_integral_v<T>){auto raw=integer();v=T(raw);require(uint64_t(v)==raw);}
        else if constexpr(std::is_same_v<T,float>){auto raw=integer();require(raw<=UINT32_MAX);v=std::bit_cast<float>(uint32_t(raw));require(!std::isnan(v));}
        else if constexpr(std::is_same_v<T,double>){v=std::bit_cast<double>(integer());require(!std::isnan(v));}
        else SnapshotAccess::fields(*this,v);
    }
    void value(std::string &s){auto n=count(1);s.assign(bytes.substr(offset,n));offset+=n;}
    template<class A,class B> void value(std::pair<A,B> &v){(*this)(v.first,v.second);}
    template<class T,size_t N> void value(std::array<T,N> &v){for(auto &x:v)value(x);}
    void value(std::vector<bool> &v){auto n=count(1);v.assign(n,false);for(size_t i=0;i<n;++i){bool x=false;value(x);v[i]=x;}}
    template<class T> void value(std::vector<T> &v){auto n=count(sizeof(T));v.clear();v.resize(n);for(auto &x:v)value(x);}
    template<class T> void value(std::deque<T> &v){auto n=count(sizeof(T));v.clear();v.resize(n);for(auto &x:v)value(x);}
    template<class T> void value(std::set<T> &v){auto n=count(sizeof(T)+32);v.clear();for(size_t i=0;i<n;++i){T x{};value(x);require(v.insert(std::move(x)).second);}}
    template<class K,class V> void value(std::unordered_map<K,V> &v){auto n=count(sizeof(std::pair<K,V>)+32);v.clear();for(size_t i=0;i<n;++i){K k{};V x{};(*this)(k,x);require(v.emplace(std::move(k),std::move(x)).second);}}
    template<class T> void value(std::optional<T> &v){bool present=false;value(present);v.reset();if(present){if constexpr(std::is_same_v<T,native_motion::PlayerAdapter>)v.emplace(1);else v.emplace();value(*v);}}
    template<class T> void value(std::shared_ptr<T> &v){bool present=false;value(present);v.reset();if(present){auto candidate=std::make_shared<std::remove_const_t<T>>();value(*candidate);v=std::move(candidate);}}
    void end()const{require(offset==bytes.size(),"Trailing expedition snapshot data");}
};
} // namespace dw::snapshot
