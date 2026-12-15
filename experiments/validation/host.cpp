// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"
#include "profile_tree.hpp"
#include "metrics.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
namespace experiment {
Metrics metrics; bool enabled=false; unsigned phase=header; std::uint64_t previous=0;
std::uint64_t clock() noexcept {return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
}
int main(int argc,char** argv)
{
 if(argc!=3)return 2;
 std::ifstream file(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
 unsigned devices=static_cast<unsigned>(std::strtoul(argv[2],nullptr,10));
 auto defaults=themis::device_tree::parse(bytes);
 themis::validation_limits limits;limits.max_work=1073741824;
 std::uint64_t samples[5]{};themis::result<themis::device_tree> parsed;
 for(auto& sample:samples){auto start=experiment::clock();parsed=themis::device_tree::parse(bytes,limits);sample=experiment::clock()-start;}
 if(!parsed)return 3;
 for(unsigned i=0;i<5;++i)for(unsigned j=i+1;j<5;++j)if(samples[j]<samples[i]){auto t=samples[i];samples[i]=samples[j];samples[j]=t;}
 auto start=experiment::clock();auto found=parsed.value.find_compatible("themis,peripheral",devices-1);auto discovery=experiment::clock()-start;
 if(!found)return 4;
 profiled_themis::validation_limits plimits;plimits.max_work=limits.max_work;
 experiment::reset();start=experiment::clock();auto profile=profiled_themis::device_tree::parse(bytes,plimits);auto profile_time=experiment::clock()-start;experiment::finish();
 if(!profile)return 5;
 std::printf("{\"bytes\":%zu,\"peripherals\":%u,\"default_status\":\"%s\",\"baseline_ns_median\":%llu,\"discovery_ns\":%llu,\"instrumented_ns\":%llu,\"stages\":[",bytes.size(),devices,themis::error_name(defaults.status),(unsigned long long)samples[2],(unsigned long long)discovery,(unsigned long long)profile_time);
 const char* names[]={"header","reservations","structure","siblings","properties","phandles","semantics"};
 for(unsigned i=0;i<experiment::phase_count;++i){auto& m=experiment::metrics;std::printf("%s{\"name\":\"%s\",\"ns\":%llu,\"token_reads\":%llu,\"charged_work\":%llu,\"scan_starts\":%llu}",i?",":"",names[i],(unsigned long long)m.ticks[i],(unsigned long long)m.reads[i],(unsigned long long)m.work[i],(unsigned long long)m.scans[i]);}
 std::puts("]}");
}
