#include "../include/memory_reader.h"
#include <dlfcn.h>
#include <unistd.h>
#include <cstdio>
#include <cstdint>
int main(int argc,char** argv){
 if(argc!=2)return 2;alarm(12);
 void* h=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);if(!h){puts("FAIL load");return 3;}
 auto factory=reinterpret_cast<memtool::MemoryReader*(*)()>(dlsym(h,"create_memory_reader"));
 if(!factory){puts("FAIL factory");return 4;}
 auto* reader=factory();if(!reader||!reader->init(getpid())||reader->pid()!=getpid()){puts("FAIL init");return 5;}
 volatile uint64_t target=0x123456789abcdef0ULL;uint64_t result=0,changed=0x1020304050607080ULL;
 if(!reader->read((uintptr_t)&target,&result,sizeof(result))||result!=target){puts("FAIL read");return 6;}
 if(!reader->write((uintptr_t)&target,&changed,sizeof(changed))||target!=changed){puts("FAIL write");return 7;}
 if(reader->check_pages((uintptr_t)&target,sizeof(target))!=nullptr){puts("FAIL unsupported query");return 8;}
 reader->close();reader->close();if(reader->pid()>0){puts("FAIL close");return 9;}
 dlclose(h);puts("PASS factory/init/pid/read/write/residency/close");return 0;
}
