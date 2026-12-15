// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstdint>
namespace tltext {
using S=std::string;
inline std::vector<uint32_t> scalars(const S&s){
 std::vector<uint32_t> v;v.reserve(s.size());
 for(size_t i=0;i<s.size();){uint32_t c=(unsigned char)s[i++],n=0,m=0;
 if(c<128){}else if(c>=194&&c<=223){c&=31;n=1;m=128;}else if(c>=224&&c<=239){c&=15;n=2;m=2048;}else if(c>=240&&c<=244){c&=7;n=3;m=65536;}else throw std::runtime_error("Invalid UTF-8");
 if(i+n>s.size())throw std::runtime_error("Truncated UTF-8");for(uint32_t j=0;j<n;j++){uint32_t b=(unsigned char)s[i++];if((b&192)!=128)throw std::runtime_error("Invalid UTF-8");c=(c<<6)|(b&63);}
 if(c<m||c>0x10ffff||(c>=0xd800&&c<=0xdfff))throw std::runtime_error("Invalid Unicode scalar");v.push_back(c);}
 return v;
}
inline void append(S&s,uint32_t c){if(c<128)s+=(char)c;else if(c<2048){s+=(char)(192|(c>>6));s+=(char)(128|(c&63));}else if(c<65536){s+=(char)(224|(c>>12));s+=(char)(128|((c>>6)&63));s+=(char)(128|(c&63));}else{s+=(char)(240|(c>>18));s+=(char)(128|((c>>12)&63));s+=(char)(128|((c>>6)&63));s+=(char)(128|(c&63));}}
inline S lower(const S&s){static const auto u=scalars(u8"ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬĐÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴ"),l=scalars(u8"àáảãạăằắẳẵặâầấẩẫậđèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵ");S o;for(auto c:scalars(s)){if(c>=65&&c<=90)c+=32;else{auto i=std::find(u.begin(),u.end(),c);if(i!=u.end())c=l[(size_t)(i-u.begin())];}append(o,c);}return o;}
inline bool glob(const S&s,const S&p){auto a=scalars(s),b=scalars(p);if(b.size()>256)throw std::runtime_error("Glob pattern exceeds 256 scalars");size_t i=0,j=0,star=S::npos,back=0;while(i<a.size()){if(j<b.size()&&(b[j]=='?'||(b[j]!='*'&&a[i]==b[j]))){i++;j++;}else if(j<b.size()&&b[j]=='*'){star=j++;back=i;}else if(star!=S::npos){j=star+1;i=++back;}else return false;}while(j<b.size()&&b[j]=='*')j++;return j==b.size();}
inline S replace(const S&s,const S&old,const S&value,size_t cap=1048576){if(old.empty())throw std::runtime_error("Empty replacement pattern");S o;size_t p=0;auto add=[&](const S&v,size_t pos,size_t n){if(n>cap-o.size())throw std::runtime_error("Replacement exceeds record limit");o.append(v,pos,n);};while(true){size_t at=s.find(old,p);if(at==S::npos){add(s,p,s.size()-p);break;}add(s,p,at-p);add(value,0,value.size());p=at+old.size();}return o;}
}
