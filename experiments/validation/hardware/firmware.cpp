// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mrunmoy <mrunmoy@gmail.com>
#include "themis/device_tree.hpp"
#include "profile_tree.hpp"
#include "metrics.hpp"
#include "fixture.hpp"
extern "C" void timer_start();
extern "C" std::uint64_t timer_cycles();
extern "C" void timer_stop();
extern "C" void capture_environment(volatile std::uint64_t*);
extern "C" void on_test_stack(void*, void(*)(void*), void*);
extern "C" {
volatile std::uint64_t report[128];
alignas(8) std::uint8_t input_blob[70000];
volatile std::uint32_t input_size, device_count, command_word, ready_word;
}
alignas(8) static std::uint8_t test_storage[8192+16];
namespace experiment {
Metrics metrics;bool enabled=false;unsigned phase=header;std::uint64_t previous=0;
std::uint64_t clock() noexcept {return timer_cycles();}
}
struct Context {std::span<const std::uint8_t> blob;std::uint32_t count,errors;std::uintptr_t sp;};
static Context context;
static void check(bool ok){if(!ok)report[1]=report[1]+1;}
static std::uintptr_t current_sp(){std::uintptr_t x;asm volatile("mov %0,sp":"=r"(x));return x;}
static void empty_callback(void* data){static_cast<Context*>(data)->sp=current_sp();}
static void parse_callback(void* data){auto& c=*static_cast<Context*>(data);c.sp=current_sp();themis::validation_limits limits;limits.max_work=1073741824;for(std::uint32_t i=0;i<c.count;++i){auto p=themis::device_tree::parse(c.blob,limits);if(!p||p.value.bytes().data()!=c.blob.data())++c.errors;}}
static unsigned trial(void(*callback)(void*),std::span<const std::uint8_t> blob,unsigned count)
{
 auto bottom=reinterpret_cast<std::uintptr_t>(test_storage+8),top=bottom+8192;
 auto sp=current_sp();report[15]=sp;report[16]=bottom;report[17]=top;
 if(sp>=bottom && sp<top){check(false);return 8192;}
 for(unsigned i=0;i<sizeof(test_storage);++i)test_storage[i]=(i<8||i>=8200)?0xd3:0xa5;
 context={blob,count,0,0};on_test_stack(reinterpret_cast<void*>(top),callback,&context);
 check(context.sp>=bottom&&context.sp<=top&&context.sp%8==0);
 if(context.sp%8)report[18]=report[18]+1;
 for(unsigned i=0;i<8;++i)if(test_storage[i]!=0xd3||test_storage[8200+i]!=0xd3){report[19]=report[19]+1;check(false);}
 report[14]=report[14]+context.errors;check(context.errors==0);
 unsigned untouched=0;while(untouched<8192&&test_storage[8+untouched]==0xa5)++untouched;
 return 8192-untouched;
}
extern "C" void run_qualification()
{
 ready_word=0x52445931;
 for(;;){while(!command_word)asm volatile("nop");auto mode=command_word;command_word=0;for(auto& word:report)word=0;
 capture_environment(report+20);timer_start();report[2]=input_size;report[3]=device_count;report[9]=8192;
 if(input_size>sizeof(input_blob)){check(false);timer_stop();report[0]=0x49564e53;continue;}
 auto blob=std::span<const std::uint8_t>(input_blob,input_size);
 auto defaults=themis::device_tree::parse(blob);report[4]=static_cast<unsigned>(defaults.status);
 auto start=timer_cycles();report[65]=trial(parse_callback,blob,1);report[5]=timer_cycles()-start;
 // Baseline measurement includes the stack-switch and fresh-watermark harness;
 // separately time a direct parse for uncontaminated parser timing.
 themis::validation_limits limits;limits.max_work=1073741824;
 start=timer_cycles();auto parsed=themis::device_tree::parse(blob,limits);report[67]=timer_cycles()-start;check(bool(parsed));
 start=timer_cycles();auto found=parsed.value.find_compatible("themis,peripheral",device_count-1);report[7]=timer_cycles()-start;check(bool(found));
 profiled_themis::validation_limits plimits;plimits.max_work=limits.max_work;
 experiment::reset();start=timer_cycles();auto instrumented=profiled_themis::device_tree::parse(blob,plimits);report[6]=timer_cycles()-start;experiment::finish();check(bool(instrumented));
 for(unsigned i=0;i<experiment::phase_count;++i){report[36+i]=experiment::metrics.ticks[i];report[43+i]=experiment::metrics.reads[i];report[50+i]=experiment::metrics.work[i];report[57+i]=experiment::metrics.scans[i];}
 if(mode==1){report[66]=1;report[10]=trial(empty_callback,themis_assets::fixture_dtb,1);report[11]=trial(parse_callback,themis_assets::fixture_dtb,1);report[12]=trial(parse_callback,themis_assets::fixture_dtb,100);report[13]=trial(parse_callback,themis_assets::fixture_dtb,1000);}
 timer_stop();report[0]=0x49564e53;
 }
}
