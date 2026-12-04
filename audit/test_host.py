"""Compile and execute production C functions with Windows host HAL stubs.
No hardware access. Requires local MSYS2 UCRT GCC; generated C is auditable.
"""
from pathlib import Path
import re, subprocess, os
ROOT = Path(__file__).resolve().parent.parent
main_source = (ROOT / 'Core/Src/main.c').read_text()
assert main_source.index('SetupFirmwareProtection();') < main_source.index('&& FirmwareIsBootable()')
assert 'setupStatus == HAL_OK && FirmwareIsBootable()' in main_source
old_main = (ROOT / 'audit/original/Core/Src/main.c').read_text()
old_header = (ROOT / 'audit/original/Core/Modules/Internal Memory/internal_flash.h').read_text()
new_header = (ROOT / 'Core/Modules/Internal Memory/internal_flash.h').read_text()
for name, old_source in [('BOOTLOADER_SIGNATURE', old_main), ('USER_FLASH_SIGNATURE', old_header)]:
    pattern = r'^#define\s+' + name + r'\s+([^\r\n]+)'
    assert re.search(pattern, old_source, re.M).group(1).strip() == re.search(pattern, new_header, re.M).group(1).strip()

OUT = ROOT / 'audit' / 'host-tests'
OUT.mkdir(exist_ok=True)

def function(text, name):
    m = re.search(r'^(?:static )?[\w*]+\s+' + name + r'\([^;]*?\)\s*\{', text, re.M)
    assert m, name
    pos = m.end(); depth = 1
    while depth:
        if text[pos] == '{': depth += 1
        elif text[pos] == '}': depth -= 1
        pos += 1
    return text[m.start():pos] + '\n'

flash = (ROOT / 'Core/Modules/Internal Memory/internal_flash.c').read_text()
flash = re.sub(r'^#include.*$', '', flash, flags=re.M)
app = (ROOT / 'Core/Apps/app_modbus.c').read_text().split('#define MODBUS_STACK_SIZE')[0]
app = re.sub(r'^#include.*$|^modbusHandler_t ModbusH;|^extern UART_HandleTypeDef.*$', '', app, flags=re.M)
mod = (ROOT / 'Core/Modules/modbus/Modbus.c').read_text()
header = (ROOT / 'Core/Modules/modbus/Modbus.h').read_text()
header = re.sub(r'/\*.*?\*/', '', header, flags=re.S)
enums = '\n'.join(re.findall(r'(?:typedef )?enum[^\{]*\{.*?\}[^;]*;', header, re.S))
config = (ROOT / 'Core/Modules/modbus/ModbusConfig.h').read_text()
max_buffer = re.search(r'^#define MAX_BUFFER\s+(\d+)', config, re.M).group(1)
flash_header = (ROOT / 'Core/Modules/Internal Memory/internal_flash.h').read_text()
constants = '\n'.join(line for line in flash_header.splitlines() if line.startswith(('#define USER_FLASH', '#define BOOTLOADER_SIGNATURE')))
app_constants = '\n'.join(line for line in (ROOT / 'Core/Apps/app_modbus.h').read_text().splitlines() if line.startswith('#define UPDATE_FW'))
ring = re.search(r'typedef struct\s*\{\s*uint8_t uxBuffer.*?\}modbusRingBuffer_t;', header, re.S).group(0)
support = re.search(r'const unsigned char fctsupported\[\].*?;', mod, re.S).group(0)
preamble = r'''
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <setjmp.h>
#include <windows.h>
typedef enum {HAL_OK, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT} HAL_StatusTypeDef;
typedef int IWDG_HandleTypeDef;
IWDG_HandleTypeDef hiwdg;
struct {uint32_t OPTR;} flash_regs;
struct {uint32_t MEMRMP;} syscfg_regs;
#define FLASH (&flash_regs)
#define SYSCFG (&syscfg_regs)
#define FLASH_SIZE 0x100000U
#define FLASH_BANK_SIZE 0x80000U
#define FLASH_BASE 0x08000000U
#define FLASH_PAGE_SIZE 4096U
#define FLASH_OPTR_RDP 0xFFU
#define OB_RDP_LEVEL_0 0xAAU
#define OB_RDP_LEVEL_1 0xBBU
#define OB_RDP_LEVEL_2 0xCCU
#define OPTIONBYTE_RDP 2U
#define FLASH_OPTR_DBANK 0x400000U
#define SYSCFG_MEMRMP_FB_MODE 0x100U
#define FLASH_FLAG_BSY 1U
#define FLASH_FLAG_ALL_ERRORS 0xFFFFU
#define FLASH_TYPEPROGRAM_DOUBLEWORD 0U
#define FLASH_TYPEERASE_PAGES 0U
#define FLASH_BANK_1 1U
#define FLASH_BANK_2 2U
#define __HAL_FLASH_GET_FLAG(x) busy
#define __HAL_FLASH_CLEAR_FLAG(x) ((void)0)
typedef struct { uint32_t TypeErase, Banks, Page, NbPages; } FLASH_EraseInitTypeDef;
static unsigned busy, unlock_fail, erase_fail, program_fail, corrupt, program_calls, erase_calls, reset_calls;
static int locked=1;
HAL_StatusTypeDef HAL_FLASH_Unlock(void) {if(unlock_fail) return HAL_ERROR; locked=0; return HAL_OK;}
HAL_StatusTypeDef HAL_FLASH_Lock(void) {locked=1;return HAL_OK;}
HAL_StatusTypeDef HAL_IWDG_Refresh(IWDG_HandleTypeDef *x) {(void)x; return HAL_OK;}
void NVIC_SystemReset(void) {reset_calls++;}
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *e, uint32_t *error) {
    assert(!locked && e->Page < 128 && e->NbPages == 1);
    if (erase_fail) return HAL_ERROR;
    uintptr_t address=FLASH_BASE+(e->Banks-1)*FLASH_BANK_SIZE+e->Page*FLASH_PAGE_SIZE;
    assert(address>=0x08020000U && address+FLASH_PAGE_SIZE<=0x080CF000U);
    memset((void*)address,255,FLASH_PAGE_SIZE); ++erase_calls; *error=0xFFFFFFFFU; return HAL_OK;
}
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t value) {
    (void)type; assert(!locked && !(address&7U));
    assert((address>=0x08020000U && address+8U<=0x080CF000U) ||
           (address>=0x080CFFF8U && address+8U<=0x080D0040U));
    ++program_calls;
    if(program_fail) return HAL_ERROR;
    *(uint64_t*)(uintptr_t)address=value ^ (corrupt ? 1U : 0U); return HAL_OK;
}

typedef struct {uint32_t OptionType,RDPLevel;} FLASH_OBProgramInitTypeDef;
static unsigned ob_unlock_fail,ob_program_fail,ob_program_corrupt,ob_program_skip;
static unsigned ob_program_calls,ob_launch_calls,ob_unlock_calls,ob_lock_calls;
static int ob_locked=1,ob_reset_on_launch;
static HAL_StatusTypeDef ob_launch_status=HAL_ERROR;
static jmp_buf ob_reset_target;
HAL_StatusTypeDef HAL_FLASH_OB_Unlock(void) {
    ++ob_unlock_calls;assert(!locked);
    if(ob_unlock_fail)return HAL_ERROR;
    ob_locked=0;return HAL_OK;
}
HAL_StatusTypeDef HAL_FLASH_OB_Lock(void) {++ob_lock_calls;ob_locked=1;return HAL_OK;}
HAL_StatusTypeDef HAL_FLASHEx_OBProgram(FLASH_OBProgramInitTypeDef *options) {
    assert(!locked && !ob_locked);
    assert(options->OptionType==OPTIONBYTE_RDP && options->RDPLevel==OB_RDP_LEVEL_1);
    assert((FLASH->OPTR&FLASH_OPTR_RDP)==OB_RDP_LEVEL_0);
    assert(!memcmp((void*)(uintptr_t)0x080CFFF8U,
        "012d24a19088a885867adeb5019103b56e356de5dad2e9c4a800a8a7b404f08b",65));
    ++ob_program_calls;
    if(ob_program_fail)return HAL_ERROR;
    if(!ob_program_skip)FLASH->OPTR=(FLASH->OPTR&~FLASH_OPTR_RDP)|options->RDPLevel;
    if(ob_program_corrupt)FLASH->OPTR^=0x10000U;
    return HAL_OK;
}
HAL_StatusTypeDef HAL_FLASH_OB_Launch(void) {
    ++ob_launch_calls;assert(!locked && !ob_locked);
    assert((FLASH->OPTR&FLASH_OPTR_RDP)==OB_RDP_LEVEL_1);
    if(ob_reset_on_launch){locked=ob_locked=1;longjmp(ob_reset_target,1);}
    return ob_launch_status;
}
uint8_t isFlashRangeEmpty(uint32_t, uint32_t);
uint8_t isFlashPageEmpty(uint32_t);
'''
proto = '''
typedef union {uint8_t u8[4]; uint16_t u16[2];uint32_t u32;} bytesFields;
uint8_t RingGetNBytes(modbusRingBuffer_t *, uint8_t *, uint8_t);
void RingClear(modbusRingBuffer_t *);
typedef struct {uint8_t u8Buffer[MAX_BUFFER]; uint8_t u8BufferSize; uint16_t u16regsize, u16errCnt;uint16_t *u16regs;} modbusHandler_t;
'''
functions = ''.join(function(mod,n) for n in ['word','calcCRC','RingClear','RingAdd','RingGetNBytes','RingGetAllBytes','validateRequest'])
integration = r'''
static uint8_t last_exception;
static void buildException(uint8_t error, modbusHandler_t *h) {(void)h;last_exception=error;}
static void sendTxBuffer(modbusHandler_t *h) {(void)h;}
'''+function(mod, 'process_FC16')
tests = r'''
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x);exit(1);} } while(0)
static void crc_frame(modbusHandler_t *h) {
    uint16_t crc=calcCRC(h->u8Buffer,h->u8BufferSize-2U);
    h->u8Buffer[h->u8BufferSize-2U]=crc>>8;
    h->u8Buffer[h->u8BufferSize-1U]=crc;
}
static modbusHandler_t packet(unsigned fc, unsigned addr, unsigned qty, unsigned bytes) {
    modbusHandler_t h={0}; h.u16regsize=5000; h.u8BufferSize=(fc==15||fc==16)?9+bytes:8;
    h.u8Buffer[0]=17;h.u8Buffer[1]=fc;h.u8Buffer[2]=addr>>8;h.u8Buffer[3]=addr;
    h.u8Buffer[4]=qty>>8;h.u8Buffer[5]=qty;h.u8Buffer[6]=bytes;crc_frame(&h);return h;
}
static void signature_tests(void) {
    uint8_t *record=(uint8_t*)(uintptr_t)USER_FLASH_SIGNATURE;
    const char expected[]="012d24a19088a885867adeb5019103b56e356de5dad2e9c4a800a8a7b404f08b";
    CHECK(USER_FLASH_SIGNATURE==0x080CFFF8U);
    CHECK(!strcmp(BOOTLOADER_SIGNATURE,expected));
    unsigned oldErase=erase_calls,oldProgram=program_calls;
    CHECK(EnsureFirmwareSignature()==HAL_ERROR); /* occupied footprint */
    CHECK(program_calls==oldProgram && erase_calls==oldErase);
    memset(record,255,72);
    record[8]=0x12; /* check all words before writing the first word */
    CHECK(EnsureFirmwareSignature()==HAL_ERROR);
    CHECK(program_calls==oldProgram && record[0]==255);
    memset(record,255,72);record[71]=0x12;
    CHECK(EnsureFirmwareSignature()==HAL_ERROR);CHECK(program_calls==oldProgram);
    memset(record,255,72);
    FLASH->OPTR=0;CHECK(EnsureFirmwareSignature()==HAL_ERROR);
    CHECK(program_calls==oldProgram);FLASH->OPTR=FLASH_OPTR_DBANK;
    unlock_fail=1;CHECK(EnsureFirmwareSignature()==HAL_ERROR);unlock_fail=0;
    program_fail=1;CHECK(EnsureFirmwareSignature()==HAL_ERROR);program_fail=0;
    CHECK(locked && record[0]==255);
    corrupt=1;CHECK(EnsureFirmwareSignature()==HAL_ERROR);corrupt=0;
    oldProgram=program_calls;
    CHECK(EnsureFirmwareSignature()==HAL_ERROR);CHECK(program_calls==oldProgram);
    memset(record,255,72); /* simulated external recovery; helper never erases */
    CHECK(EnsureFirmwareSignature()==HAL_OK);
    CHECK(program_calls==oldProgram+9 && erase_calls==oldErase && locked);
    CHECK(!memcmp(record,expected,sizeof(expected)));
    for(unsigned i=65;i<72;++i)CHECK(record[i]==255);
    CHECK(record[-1]==0xA5 && record[72]==0xA5);
    oldProgram=program_calls;
    record[65]=0x42; /* old implementation read one byte beyond string */
    CHECK(EnsureFirmwareSignature()==HAL_OK);
    CHECK(record[65]==0x42 && program_calls==oldProgram && erase_calls==oldErase);
    FLASH->OPTR=0;CHECK(EnsureFirmwareSignature()==HAL_OK);FLASH->OPTR=FLASH_OPTR_DBANK;
    CHECK(program_calls==oldProgram);
    CHECK(writeToInternalFlash(USER_FLASH_SIGNATURE,expected,sizeof(expected))==HAL_ERROR);
}

static void rdp_setup_tests(void) {
    uint8_t *record=(uint8_t*)(uintptr_t)USER_FLASH_SIGNATURE;
    const uint32_t otherOptions=FLASH_OPTR_DBANK|0x00120000U;
    const unsigned initialErases=erase_calls;
    /* No option writes when signature conflicts or cannot be programmed. */
    memset(record,0,72);FLASH->OPTR=otherOptions|OB_RDP_LEVEL_0;
    CHECK(SetupFirmwareProtection()==HAL_ERROR);
    CHECK(ob_program_calls==0 && ob_unlock_calls==0 && ob_launch_calls==0);
    memset(record,255,72);program_fail=1;
    CHECK(SetupFirmwareProtection()==HAL_ERROR);program_fail=0;
    CHECK(ob_program_calls==0 && ob_unlock_calls==0);
    /* First boot: write/readback signature before any RDP programming. */
    unsigned beforePrograms=program_calls;
    ob_reset_on_launch=1;
    if(setjmp(ob_reset_target)==0){SetupFirmwareProtection();CHECK(0);}
    CHECK(program_calls==beforePrograms+9);
    CHECK(ob_program_calls==1 && ob_launch_calls==1);
    CHECK(FLASH->OPTR==(otherOptions|OB_RDP_LEVEL_1));
    CHECK(!memcmp(record,BOOTLOADER_SIGNATURE,65));
    CHECK(locked && ob_locked && erase_calls==initialErases);
    /* Subsequent boot must not reprogram/reload, including every alternate
     * RDP1 encoding and existing RDP2. Never request a downgrade. */
    for(unsigned rdp=0;rdp<256;++rdp){
        if(rdp==OB_RDP_LEVEL_0)continue;
        FLASH->OPTR=otherOptions|rdp;
        CHECK(SetupFirmwareProtection()==HAL_OK);
        CHECK(FLASH->OPTR==(otherOptions|rdp));
        CHECK(ob_program_calls==1 && ob_launch_calls==1 && program_calls==beforePrograms+9);
    }
    /* Existing signature + RDP0: retry protection, preserving signature. */
    FLASH->OPTR=otherOptions|OB_RDP_LEVEL_0;
    if(setjmp(ob_reset_target)==0){SetupFirmwareProtection();CHECK(0);}
    CHECK(ob_program_calls==2 && ob_launch_calls==2 && program_calls==beforePrograms+9);
    ob_reset_on_launch=0;
    /* Errors cannot continue into the app or launch partially failed options. */
    FLASH->OPTR=otherOptions|OB_RDP_LEVEL_0;busy=1;
    CHECK(SetupFirmwareProtection()==HAL_BUSY);busy=0;
    unlock_fail=1;CHECK(SetupFirmwareProtection()==HAL_ERROR);unlock_fail=0;
    CHECK(ob_program_calls==2 && ob_launch_calls==2);
    ob_unlock_fail=1;CHECK(SetupFirmwareProtection()==HAL_ERROR);ob_unlock_fail=0;
    CHECK(locked && ob_locked && ob_program_calls==2 && ob_launch_calls==2);
    ob_program_fail=1;CHECK(SetupFirmwareProtection()==HAL_ERROR);ob_program_fail=0;
    CHECK(locked && ob_locked && ob_program_calls==3 && ob_launch_calls==2);
    ob_program_skip=1;CHECK(SetupFirmwareProtection()==HAL_ERROR);ob_program_skip=0;
    CHECK(locked && ob_locked && ob_launch_calls==2);
    ob_program_corrupt=1;CHECK(SetupFirmwareProtection()==HAL_ERROR);ob_program_corrupt=0;
    CHECK(locked && ob_locked && ob_launch_calls==2);
    FLASH->OPTR=otherOptions|OB_RDP_LEVEL_0;
    ob_launch_status=HAL_TIMEOUT;CHECK(SetupFirmwareProtection()==HAL_TIMEOUT);
    CHECK(locked && ob_locked && ob_launch_calls==3);
    FLASH->OPTR=otherOptions|OB_RDP_LEVEL_0;
    ob_launch_status=HAL_OK;CHECK(SetupFirmwareProtection()==HAL_ERROR);
    CHECK(locked && ob_locked && ob_launch_calls==4);
    FLASH->OPTR=OB_RDP_LEVEL_0;CHECK(SetupFirmwareProtection()==HAL_ERROR);
    CHECK(ob_launch_calls==4 && erase_calls==initialErases);
    CHECK(record[-1]==0xA5 && record[72]==0xA5);
    FLASH->OPTR=otherOptions|OB_RDP_LEVEL_1;
}
static void parser_tests(void) {
    modbusHandler_t h=packet(6,5000,42,0);CHECK(validateRequest(&h)==EXC_ADDR_RANGE);
    h=packet(6,4999,42,0);CHECK(!validateRequest(&h));
    h=packet(3,0,0,0);CHECK(validateRequest(&h));
    h=packet(3,0,125,0);CHECK(!validateRequest(&h));
    h=packet(3,0,126,0);CHECK(validateRequest(&h));
    h=packet(16,2000,123,246);CHECK(!validateRequest(&h));
    h=packet(16,2000,25,50);CHECK(!validateRequest(&h));
    h.u8BufferSize=10;crc_frame(&h);CHECK(validateRequest(&h));
    h=packet(16,2000,3,4);CHECK(validateRequest(&h));
    h=packet(5,0,0xFF01,0);CHECK(validateRequest(&h));
    h=packet(1,65535,2,0);CHECK(validateRequest(&h));
    h=packet(1,65535,1,0);CHECK(!validateRequest(&h));
    h=packet(3,0,1,0);h.u8Buffer[7]^=1;CHECK(validateRequest(&h)==(uint8_t)ERR_BAD_CRC);
    /* Reproducible CRC-valid malformed frame fuzzing, verify accepted bounds. */
    srand(173);
    for(unsigned j=0;j<100000;++j) {
        unsigned fc=fctsupported[rand()%sizeof(fctsupported)];
        unsigned count=(j%3==0)?rand()%2001:rand()%65536;
        unsigned addr=rand()%65536, bytes=rand()%247;
        h=packet(fc,addr,count,bytes);
        if(j%5==0){h.u8BufferSize=2+rand()%254;crc_frame(&h);}
        if(!validateRequest(&h)) {
            CHECK(h.u8BufferSize>=8);
            if(fc==16||fc==3||fc==4){CHECK(count>0&&count<=125&&addr+count<=5000);}
            if(fc==16){CHECK(count<=123&&bytes==count*2&&h.u8BufferSize==9+bytes);}
            if(fc==15||fc==1||fc==2){CHECK(count>0&&addr+count<=65536&&addr+count<=80000);}
            if(fc==15){CHECK(bytes==(count+7)/8&&h.u8BufferSize==9+bytes);}
            if(fc==6)CHECK(addr<5000);
        }
    }
    modbusRingBuffer_t ring={0};uint8_t buf[MAX_BUFFER];
    for(unsigned i=0;i<255;++i)RingAdd(&ring,(uint8_t)i);
    CHECK(ring.u8available==255&&!ring.overflow);
    CHECK(RingGetAllBytes(&ring,buf)==255);
    for(unsigned i=0;i<255;++i)CHECK(buf[i]==i);
    for(unsigned i=0;i<1024;++i)RingAdd(&ring,(uint8_t)i);
    CHECK(ring.u8available==255&&ring.overflow);
}
static void start_update(unsigned size) {
    CHECK(!BootloaderCommand(UPDATE_FW_COMMAND));CHECK(!BootloaderReadRequest());
    CHECK(!BootloaderCommand(UPDATE_FW_COMMAND_READY));
    uint16_t regs[4]={size>>16,size,0,0};CHECK(!BootloaderRegisters(1000,regs,4));
}
static void feed(const uint8_t *data, unsigned count) {
    uint16_t regs[123];assert(count<=246);
    memset(regs,255,sizeof(regs));
    for(unsigned i=0;i<count;++i) {
        if(i%2==0)regs[i/2]=(regs[i/2]&0xFF00)|data[i];
        else regs[i/2]=(regs[i/2]&0xFF)|((uint16_t)data[i]<<8);
    }
    CHECK(!BootloaderRegisters(2000,regs,(count+1)/2));
}
static void update_tests(void) {
    static uint8_t data[0xAF000];
    for(unsigned i=0;i<sizeof(data);++i)data[i]=(uint8_t)(i*17+3);
    uint32_t stack=0x20050000,entry=USER_FLASH_START+9;
    memcpy(data,&stack,4);memcpy(data+4,&entry,4);
    CHECK(!BootloaderCommand(UPDATE_FW_COMMAND));
    erase_fail=1;CHECK(BootloaderReadRequest()==EXC_EXECUTE);erase_fail=0;
    CHECK(BootloaderCommand(UPDATE_FW_COMMAND_READY)==EXC_EXECUTE);
    unsigned sizes[]={9,15,16,17,47,48,49,247,1024,0x60011,0xAF000};
    for(unsigned t=0;t<sizeof(sizes)/sizeof(sizes[0]);++t) {
        unsigned size=sizes[t];start_update(size);
        for(unsigned off=0;off<size;) {
            unsigned chunk=(t%2==0)?6:246;
            if(chunk>size-off)chunk=size-off;
            feed(data+off,chunk);off+=chunk;
            CHECK(!FirmwareIsBootable());
        }
        CHECK(!BootloaderCommand(UPDATE_FW_COMMAND_DONE));CHECK(FirmwareIsBootable());
        CHECK(!memcmp((void*)(uintptr_t)USER_FLASH_START,data,size));
        for(unsigned i=size;i<((size+7)&~7U);++i)CHECK(*(uint8_t*)(uintptr_t)(USER_FLASH_START+i)==255);
        CHECK(*(uint8_t*)(uintptr_t)(USER_FLASH_START-1)==0xA5);
        CHECK(*(uint8_t*)(uintptr_t)USER_FLASH_LIMIT==0xA5);
        CHECK(locked);BootloaderAfterReply();CHECK(reset_calls==t+1);
    }
    start_update(48);feed(data,16);CHECK(BootloaderCommand(UPDATE_FW_COMMAND_DONE)==EXC_EXECUTE);CHECK(!FirmwareIsBootable());
    start_update(48);program_fail=1;uint16_t regs[24]={0};CHECK(BootloaderRegisters(2000,regs,24)==EXC_EXECUTE);program_fail=0;
    CHECK(BootloaderCommand(UPDATE_FW_COMMAND_DONE)==EXC_EXECUTE);CHECK(!FirmwareIsBootable());
    start_update(16);feed(data,16);program_fail=1;CHECK(BootloaderCommand(UPDATE_FW_COMMAND_DONE)==EXC_EXECUTE);program_fail=0;CHECK(!FirmwareIsBootable());
    start_update(16);CHECK(BootloaderRegisters(2000,regs,24)==EXC_EXECUTE);CHECK(!FirmwareIsBootable());
    start_update(16);memset(data,0,8);feed(data,16);CHECK(BootloaderCommand(UPDATE_FW_COMMAND_DONE)==EXC_EXECUTE);CHECK(!FirmwareIsBootable());
}
int main(void) {
    CHECK(VirtualAlloc((void*)(uintptr_t)FLASH_BASE,FLASH_SIZE,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==(void*)(uintptr_t)FLASH_BASE);
    memset((void*)(uintptr_t)FLASH_BASE,0xA5,FLASH_SIZE);FLASH->OPTR=FLASH_OPTR_DBANK;
    CHECK(Flash_LayoutSupported());CHECK(Flash_GetPage(0x08080000)==0);CHECK(Flash_GetPage(0x080CE000)==78);
    CHECK(Flash_GetBank(0x08080000)==FLASH_BANK_2);CHECK(Flash_GetPage(0x0807F000)==127);
    CHECK(eraseFlashPage(FLASH_BASE)==HAL_ERROR);CHECK(eraseFlashPage(USER_FLASH_LIMIT)==HAL_ERROR);
    uint64_t value=0x123456789ABCDEF0ULL;
    CHECK(writeToInternalFlash(FLASH_BASE,&value,8)==HAL_ERROR);
    CHECK(writeToInternalFlash(USER_FLASH_LIMIT-8,&value,9)==HAL_ERROR);
    CHECK(writeToInternalFlash(USER_FLASH_START+1,&value,8)==HAL_ERROR);
    CHECK(writeToInternalFlash(USER_FLASH_START,&value,SIZE_MAX)==HAL_ERROR);
    CHECK(formatDataWithCheck(USER_FLASH_START,USER_FLASH_END)==HAL_ERROR);
    FLASH->OPTR=0;CHECK(!Flash_LayoutSupported());CHECK(eraseFlashPage(USER_FLASH_START)==HAL_ERROR);FLASH->OPTR=FLASH_OPTR_DBANK;
    SYSCFG->MEMRMP=SYSCFG_MEMRMP_FB_MODE;CHECK(!Flash_LayoutSupported());SYSCFG->MEMRMP=0;
    busy=1;CHECK(eraseFlashPage(USER_FLASH_START)==HAL_BUSY);busy=0;
    unlock_fail=1;CHECK(eraseFlashPage(USER_FLASH_START)==HAL_ERROR);unlock_fail=0;
    CHECK(eraseFlashPage(USER_FLASH_START)==HAL_OK);corrupt=1;CHECK(writeToInternalFlash(USER_FLASH_START,&value,8)==HAL_ERROR);corrupt=0;CHECK(locked);
    CHECK(FirmwareVectorsValid(0x20050000,USER_FLASH_START+9,16));
    CHECK(FirmwareVectorsValid(0x10010000,USER_FLASH_START+9,16));
    CHECK(!FirmwareVectorsValid(0xFFFFFFFF,USER_FLASH_START+9,16));
    CHECK(!FirmwareVectorsValid(0x20050004,USER_FLASH_START+9,16));
    CHECK(!FirmwareVectorsValid(0x20050000,USER_FLASH_START+8,16));
    CHECK(!FirmwareVectorsValid(0x20050000,USER_FLASH_START+17,16));
        signature_tests();rdp_setup_tests();parser_tests();update_tests();
    CHECK(EnsureFirmwareSignature()==HAL_OK);
    start_update(50);
    modbusHandler_t h=packet(16,2000,25,50);h.u16regs=ModbusDATA;
    for(unsigned i=0;i<50;++i)h.u8Buffer[7+i]=(uint8_t)i;
    CHECK(process_FC16(&h)==8);CHECK(last_exception==0);CHECK(receivedBytes==50);
    CHECK(!FirmwareIsBootable());
    CHECK(process_FC16(&h)==-1);CHECK(last_exception==EXC_EXECUTE);
    printf("PASS: %u assertions; 100000 malformed-frame trials; flash bounds, bank mapping, vector checks, stream sizes, failures, ring overflow, legacy signature preservation and signature-then-RDP1 setup.\n",checks);
    return 0;
}
'''
source = preamble + constants + '\n' + app_constants + '\n' + enums + '\n#define MAX_BUFFER '+ max_buffer+'\n' + ring + proto + support + functions + flash + app + integration + tests
(OUT/'test_generated.c').write_text(source)
gcc=Path('C:/msys64/ucrt64/bin/gcc.exe')
env=os.environ.copy();env['PATH']=str(gcc.parent)+os.pathsep+env['PATH']
cmd=[str(gcc),'-std=c11','-O2','-Wall','-Wextra','-Wno-int-to-pointer-cast',str(OUT/'test_generated.c'),'-o',str(OUT/'test.exe')]
subprocess.run(cmd,check=True,env=env)
result=subprocess.run([str(OUT/'test.exe')],check=True,capture_output=True,text=True,env=env)
print(result.stdout,end='');(OUT/'results.txt').write_text(result.stdout)


