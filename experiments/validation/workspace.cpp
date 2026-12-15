// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
// Duplicate-index feasibility prototype ONLY; requires a validated immutable DTB.
#include "themis/device_tree.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <span>
#include <vector>
struct Record { unsigned kind,scope,key,length,owner; };
static_assert(sizeof(Record)==20);
static unsigned be(const unsigned char* p){return unsigned(p[0])<<24|unsigned(p[1])<<16|unsigned(p[2])<<8|p[3];}
static std::size_t index(std::span<const unsigned char> b,std::span<Record> workspace){
 unsigned stack[64]{},depth=0,at=be(b.data()+8),strings=be(b.data()+12);std::size_t used=0;
 auto add=[&](Record r){if(used==workspace.size())return false;workspace[used++]=r;return true;};
 for(;;){unsigned pos=at,token=be(b.data()+at);at+=4;
  if(token==1){auto n=unsigned(std::strlen(reinterpret_cast<const char*>(b.data()+at)));if(depth>=64)return 0;if(depth&&!add({0,stack[depth-1],at,n,pos}))return 0;stack[depth++]=pos;at=(at+n+4)&~3U;}
  else if(token==2){--depth;}
  else if(token==3){unsigned length=be(b.data()+at),name=strings+be(b.data()+at+4);at+=8;auto n=unsigned(std::strlen(reinterpret_cast<const char*>(b.data()+name)));if(!add({1,stack[depth-1],name,n,stack[depth-1]}))return 0;auto text=reinterpret_cast<const char*>(b.data()+name);if(!std::strcmp(text,"phandle")||!std::strcmp(text,"linux,phandle")){if(!add({2,0,be(b.data()+at),0,stack[depth-1]}))return 0;}at=(at+length+3)&~3U;}
  else if(token==9)return used;
  else if(token!=4)return 0;
 }
}
static int compare(const Record& a,const Record& b,std::span<const unsigned char> blob){
 if(a.kind!=b.kind)return a.kind<b.kind?-1:1;if(a.scope!=b.scope)return a.scope<b.scope?-1:1;
 if(a.kind==2)return a.key<b.key?-1:a.key>b.key?1:0;
 int c=std::memcmp(blob.data()+a.key,blob.data()+b.key,std::min(a.length,b.length));if(c)return c;
 return a.length<b.length?-1:a.length>b.length?1:0;
}
static bool unique(std::span<Record> rows,std::span<const unsigned char> blob){
 auto less=[&](const Record& a,const Record& b){return compare(a,b,blob)<0;};
 std::make_heap(rows.begin(),rows.end(),less);std::sort_heap(rows.begin(),rows.end(),less);
 for(std::size_t i=1;i<rows.size();++i)if(compare(rows[i-1],rows[i],blob)==0&&(rows[i].kind!=2||rows[i-1].owner!=rows[i].owner))return false;
 return true;
}
int main(int argc,char** argv){
 if(argc!=2)return 2;std::ifstream file(argv[1],std::ios::binary);std::vector<unsigned char>b((std::istreambuf_iterator<char>(file)),{});
 themis::validation_limits limits;limits.max_work=1073741824;if(!themis::device_tree::parse(b,limits))return 3;
 // Host driver owns allocation; index/unique themselves allocate nothing.
 std::vector<Record> space(b.size()/4);std::uint64_t times[5];std::size_t count=0;
 for(auto& t:times){auto start=std::chrono::steady_clock::now();count=index(b,space);if(!count||!unique(std::span(space).first(count),b))return 4;t=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();}
 // Explicit insufficient-capacity and duplicate rejection checks.
 if(index(b,std::span(space).first(count-1))!=0)return 5;
 if(index(b,space)!=count)return 6;space[count]=space[0];if(unique(std::span(space).first(count+1),b))return 7;
 std::sort(std::begin(times),std::end(times));
 std::printf("{\"records\":%zu,\"record_bytes\":%zu,\"fixed_depth_bytes\":256,\"index_sort_check_ns_median\":%llu,\"capacity_and_duplicate_checks\":true}\n",count,count*sizeof(Record),(unsigned long long)times[2]);
}
