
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
#define USER_FLASH_START      	0x08020000U
#define USER_FLASH_END        	0x080CEFFFU
#define USER_FLASH_LIMIT         (USER_FLASH_END + 1U) /* exclusive */
#define USER_FLASH_SIGNATURE 	0x080CFFF8U
#define BOOTLOADER_SIGNATURE "012d24a19088a885867adeb5019103b56e356de5dad2e9c4a800a8a7b404f08b"
#define UPDATE_FW_COMMAND				10012
#define UPDATE_FW_COMMAND_READY			10013
#define UPDATE_FW_COMMAND_DONE			10014
#define UPDATE_FW_UPLODING				255
typedef enum
{
    USART_HW = 1,
    USB_CDC_HW = 2,
    TCP_HW = 3,
	USART_HW_DMA = 4,
}mb_hardware_t ;
typedef enum
{
    MB_SLAVE = 3,
    MB_MASTER = 4
}mb_masterslave_t ;
typedef enum
{
    ADDRESS_BROADCAST = 0,  //!< broadcast mode -> modH->u8Buffer[ID] == 0
    ADDRESS_NORMAL = 1,     //!< normal mode -> modH->u8Buffer[ID] > 0
}mb_address_t ;
typedef enum MB_FC
{
    MB_FC_READ_COILS               = 1,	 
    MB_FC_READ_DISCRETE_INPUT      = 2,	 
    MB_FC_READ_REGISTERS           = 3,	 
    MB_FC_READ_INPUT_REGISTER      = 4,	 
    MB_FC_WRITE_COIL               = 5,	 
    MB_FC_WRITE_REGISTER           = 6,	 
    MB_FC_WRITE_MULTIPLE_COILS     = 15, 
    MB_FC_WRITE_MULTIPLE_REGISTERS = 16	 
}mb_functioncode_t;
typedef enum MESSAGE
{
    ID                             = 0, //!< ID field
    FUNC, //!< Function code position
    ADD_HI, //!< Address high byte
    ADD_LO, //!< Address low byte
    NB_HI, //!< Number of coils or registers high byte
    NB_LO, //!< Number of coils or registers low byte
    BYTE_CNT  //!< byte counter
}mb_message_t;
typedef enum COM_STATES
{
    COM_IDLE                     = 0,
    COM_WAITING                  = 1,

}mb_com_state_t;
typedef enum ERR_LIST
{
    ERR_NOT_MASTER                = -1,
    ERR_POLLING                   = -2,
    ERR_BUFF_OVERFLOW             = -3,
    ERR_BAD_CRC                   = -4,
    ERR_EXCEPTION                 = -5,
    ERR_BAD_SIZE                  = -6,
    ERR_BAD_ADDRESS               = -7,
    ERR_TIME_OUT		          = -8,
    ERR_BAD_SLAVE_ID		      = -9,
	ERR_BAD_TCP_ID		          = -10,
	ERR_OK_QUERY				  = -11

}mb_errot_t;
enum
{
    EXC_FUNC_CODE = 1,
    EXC_ADDR_RANGE = 2,
    EXC_REGS_QUANT = 3,
    EXC_EXECUTE = 4
};
enum
{
    RESPONSE_SIZE = 6,
    EXCEPTION_SIZE = 3,
    CHECKSUM_SIZE = 2
};
#define MAX_BUFFER 255
typedef struct
{
uint8_t uxBuffer[MAX_BUFFER];
uint8_t u8start;
uint8_t u8end;
uint8_t u8available;
bool    overflow;
}modbusRingBuffer_t;
typedef union {uint8_t u8[4]; uint16_t u16[2];uint32_t u32;} bytesFields;
uint8_t RingGetNBytes(modbusRingBuffer_t *, uint8_t *, uint8_t);
void RingClear(modbusRingBuffer_t *);
typedef struct {uint8_t u8Buffer[MAX_BUFFER]; uint8_t u8BufferSize; uint16_t u16regsize, u16errCnt;uint16_t *u16regs;} modbusHandler_t;
const unsigned char fctsupported[] = { MB_FC_READ_COILS,
		MB_FC_READ_DISCRETE_INPUT, MB_FC_READ_REGISTERS,
		MB_FC_READ_INPUT_REGISTER, MB_FC_WRITE_COIL, MB_FC_WRITE_REGISTER,
		MB_FC_WRITE_MULTIPLE_COILS, MB_FC_WRITE_MULTIPLE_REGISTERS };uint16_t word(uint8_t H, uint8_t L) {
	bytesFields W;
	W.u8[0] = L;
	W.u8[1] = H;

	return W.u16[0];
}
uint16_t calcCRC(uint8_t *Buffer, uint8_t u8length) {
	unsigned int temp, temp2, flag;
	temp = 0xFFFF;
	for (unsigned char i = 0; i < u8length; i++) {
		temp = temp ^ Buffer[i];
		for (unsigned char j = 1; j <= 8; j++) {
			flag = temp & 0x0001;
			temp >>= 1;
			if (flag)
				temp ^= 0xA001;
		}
	}
	// Reverse byte order.
	temp2 = temp >> 8;
	temp = (temp << 8) | temp2;
	temp &= 0xFFFF;
	// the returned value is already swapped
	// crcLo byte is first & crcHi byte is last
	return temp;

}
void RingClear(modbusRingBuffer_t *xRingBuffer) {
	xRingBuffer->u8start = 0;
	xRingBuffer->u8end = 0;
	xRingBuffer->u8available = 0;
	xRingBuffer->overflow = false;
}
void RingAdd(modbusRingBuffer_t *xRingBuffer, uint8_t u8Val) {

	xRingBuffer->uxBuffer[xRingBuffer->u8end] = u8Val;
	xRingBuffer->u8end = (xRingBuffer->u8end + 1) % MAX_BUFFER;
	if (xRingBuffer->u8available == MAX_BUFFER) {
		xRingBuffer->overflow = true;
		xRingBuffer->u8start = (xRingBuffer->u8start + 1) % MAX_BUFFER;
	} else {
		xRingBuffer->overflow = false;
		xRingBuffer->u8available++;
	}

}
uint8_t RingGetNBytes(modbusRingBuffer_t *xRingBuffer, uint8_t *buffer,
		uint8_t uNumber) {
	uint8_t uCounter;
	if (xRingBuffer->u8available == 0 || uNumber == 0)
		return 0;


	for (uCounter = 0;
			uCounter < uNumber && uCounter < xRingBuffer->u8available;
			uCounter++) {
		buffer[uCounter] = xRingBuffer->uxBuffer[xRingBuffer->u8start];
		xRingBuffer->u8start = (xRingBuffer->u8start + 1) % MAX_BUFFER;
	}
	xRingBuffer->u8available = xRingBuffer->u8available - uCounter;
	xRingBuffer->overflow = false;
	RingClear(xRingBuffer);

	return uCounter;
}
uint8_t RingGetAllBytes(modbusRingBuffer_t *xRingBuffer, uint8_t *buffer) {
	return RingGetNBytes(xRingBuffer, buffer, xRingBuffer->u8available);
}
uint8_t validateRequest(modbusHandler_t *modH) {
    if (modH->u8BufferSize < 8U) return EXC_REGS_QUANT;
	// check message crc vs calculated crc

#if ENABLE_TCP ==1
	    uint16_t u16MsgCRC;
		    u16MsgCRC= ((modH->u8Buffer[modH->u8BufferSize - 2] << 8)
		   	         | modH->u8Buffer[modH->u8BufferSize - 1]); // combine the crc Low & High bytes

	    if (modH->xTypeHW != TCP_HW)
	    {
	    	if ( calcCRC( modH->u8Buffer,  modH->u8BufferSize-2 ) != u16MsgCRC )
	    	{
	    		modH->u16errCnt ++;
	    		return ERR_BAD_CRC;
	    		}
	    }
#else
	uint16_t u16MsgCRC;
	u16MsgCRC = ((modH->u8Buffer[modH->u8BufferSize - 2] << 8)
			| modH->u8Buffer[modH->u8BufferSize - 1]); // combine the crc Low & High bytes

	if (calcCRC(modH->u8Buffer, modH->u8BufferSize - 2) != u16MsgCRC) {
		modH->u16errCnt++;
		return ERR_BAD_CRC;
	}

#endif

	// check fct code
	bool isSupported = false;
	for (uint8_t i = 0; i < sizeof(fctsupported); i++) {
		if (fctsupported[i] == modH->u8Buffer[FUNC]) {
			isSupported = 1;
			break;
		}
	}
	if (!isSupported) {
		modH->u16errCnt++;
		return EXC_FUNC_CODE;
	}

    uint32_t address = word(modH->u8Buffer[ADD_HI], modH->u8Buffer[ADD_LO]);
    uint32_t count = word(modH->u8Buffer[NB_HI], modH->u8Buffer[NB_LO]);
    uint8_t function = modH->u8Buffer[FUNC];
    uint32_t bytes;
    if (function == MB_FC_WRITE_MULTIPLE_REGISTERS || function == MB_FC_WRITE_MULTIPLE_COILS) {
        if (modH->u8BufferSize < 9U) return EXC_REGS_QUANT;
        bytes = (function == MB_FC_WRITE_MULTIPLE_REGISTERS) ? count * 2U : (count + 7U) / 8U;
        if (count == 0U || bytes > 246U || modH->u8Buffer[BYTE_CNT] != bytes ||
            modH->u8BufferSize != bytes + 9U) return EXC_REGS_QUANT;
    } else if (modH->u8BufferSize != 8U) return EXC_REGS_QUANT;

    switch (function) {
    case MB_FC_READ_COILS:
    case MB_FC_READ_DISCRETE_INPUT:
    case MB_FC_WRITE_MULTIPLE_COILS:
        if (count == 0U || count > ((function == MB_FC_WRITE_MULTIPLE_COILS) ? 1968U : 2000U))
            return EXC_REGS_QUANT;
        if (address + count > (uint32_t)modH->u16regsize * 16U || address + count > 65536U)
            return EXC_ADDR_RANGE;
        break;
    case MB_FC_WRITE_COIL:
        if (address / 16U >= modH->u16regsize) return EXC_ADDR_RANGE;
        if (count != 0U && count != 0xFF00U) return EXC_REGS_QUANT;
        break;
    case MB_FC_WRITE_REGISTER:
        if (address >= modH->u16regsize) return EXC_ADDR_RANGE;
        break;
    default:
        if (count == 0U || count > ((function == MB_FC_WRITE_MULTIPLE_REGISTERS) ? 123U : 125U))
            return EXC_REGS_QUANT;
        if (address + count > modH->u16regsize) return EXC_ADDR_RANGE;
        break;
    }
    return 0U;
}




extern IWDG_HandleTypeDef hiwdg;

/* This partition ends on a 4-KiB boundary. Single-bank 8-KiB erase would
 * erase the neighbouring signature/configuration page, so fail closed. */
uint8_t Flash_LayoutSupported(void) {
    return (FLASH_SIZE == 0x100000U) &&
           ((FLASH->OPTR & FLASH_OPTR_DBANK) != 0U) &&
           ((SYSCFG->MEMRMP & SYSCFG_MEMRMP_FB_MODE) == 0U);
}

static uint8_t Flash_ReadRangeValid(uint32_t address, size_t size) {
    return (size != 0U) && (address >= FLASH_BASE) &&
           (address < FLASH_BASE + FLASH_SIZE) &&
           (size <= FLASH_BASE + FLASH_SIZE - address);
}

static uint8_t Flash_WriteRangeValid(uint32_t address, size_t size) {
    return Flash_LayoutSupported() && (size != 0U) &&
           (address >= USER_FLASH_START) && (address < USER_FLASH_LIMIT) &&
           (size <= USER_FLASH_LIMIT - address);
}

uint32_t Flash_GetPage(uint32_t address) {
    return ((address - FLASH_BASE) % FLASH_BANK_SIZE) / FLASH_PAGE_SIZE;
}

uint32_t Flash_GetBank(uint32_t address) {
    return (address < FLASH_BASE + FLASH_BANK_SIZE) ? FLASH_BANK_1 : FLASH_BANK_2;
}

static HAL_StatusTypeDef Flash_Prepare(void) {
    /* HAL has bounded waits; never spin forever before calling it. */
    if (__HAL_FLASH_GET_FLAG(FLASH_FLAG_BSY)) return HAL_BUSY;
    HAL_StatusTypeDef status = HAL_FLASH_Unlock();
    if (status == HAL_OK) __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
    return status;
}

HAL_StatusTypeDef eraseFlashPage(uint32_t address) {
    if ((address % FLASH_PAGE_SIZE != 0U) ||
        !Flash_WriteRangeValid(address, FLASH_PAGE_SIZE)) return HAL_ERROR;
    HAL_StatusTypeDef status = Flash_Prepare();
    if (status != HAL_OK) return status;
    FLASH_EraseInitTypeDef erase = {0};
    uint32_t pageError = 0U;
    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.Banks = Flash_GetBank(address);
    erase.Page = Flash_GetPage(address);
    erase.NbPages = 1U;
    status = HAL_FLASHEx_Erase(&erase, &pageError);
    HAL_StatusTypeDef lockStatus = HAL_FLASH_Lock();
    if (status == HAL_OK) status = lockStatus;
    if ((status == HAL_OK) && !isFlashPageEmpty(address)) status = HAL_ERROR;
    return status;
}

/* Private primitive: public callers must validate their own permitted range. */
static HAL_StatusTypeDef Flash_ProgramBytes(uint32_t address, const void *data, size_t length) {
    HAL_StatusTypeDef status = Flash_Prepare();
    if (status != HAL_OK) return status;
    const uint8_t *src = data;
    for (size_t i = 0U; i < length; i += 8U) {
        uint64_t value = UINT64_MAX;
        size_t count = (length - i < 8U) ? length - i : 8U;
        memcpy(&value, src + i, count);
        /* An erased-looking ECC word is not necessarily reprogrammable.
         * Always erase a new session; do not program all-ones padding. */
        if (*(volatile uint64_t *)(address + i) != UINT64_MAX) {
            status = HAL_ERROR;
            break;
        }
        if (value != UINT64_MAX) {
            status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, address + i, value);
            if (status != HAL_OK) break;
        }
        if (*(volatile uint64_t *)(address + i) != value) {
            status = HAL_ERROR;
            break;
        }
    }
    HAL_StatusTypeDef lockStatus = HAL_FLASH_Lock();
    return (status == HAL_OK) ? lockStatus : status;
}

HAL_StatusTypeDef writeToInternalFlash(uint32_t address, const void *data, size_t length) {
    if ((data == NULL) || (length == 0U) || ((address & 7U) != 0U) ||
        !Flash_WriteRangeValid(address, length)) return HAL_ERROR;
    size_t padded = (length + 7U) & ~(size_t)7U;
    if (!Flash_WriteRangeValid(address, padded)) return HAL_ERROR;
    return Flash_ProgramBytes(address, data, length);
}

HAL_StatusTypeDef EnsureFirmwareSignature(void) {
    static const char signature[] = BOOTLOADER_SIGNATURE;
    const size_t programmedSize = (sizeof(signature) + 7U) & ~(size_t)7U;
    _Static_assert(sizeof(signature) == 65U, "Preserve the existing signature format");
    _Static_assert((USER_FLASH_SIGNATURE & 7U) == 0U, "Signature alignment");
    _Static_assert(USER_FLASH_SIGNATURE >= USER_FLASH_LIMIT, "Signature overlaps application");
    if (!Flash_ReadRangeValid(USER_FLASH_SIGNATURE, programmedSize)) return HAL_ERROR;

    /* Preserve an existing valid signature, including legacy padding bytes. */
    if (memcmp((const void *)USER_FLASH_SIGNATURE, signature, sizeof(signature)) == 0)
        return HAL_OK;

    /* Keep the original address and 64 ASCII characters plus NUL. The record
     * crosses a page boundary, which is allowed for doubleword programming.
     * Never erase either page: it may contain configuration belonging to the
     * main firmware. Check the complete 72-byte footprint before any write. */
    if (!Flash_LayoutSupported() ||
        !isFlashRangeEmpty(USER_FLASH_SIGNATURE, USER_FLASH_SIGNATURE + programmedSize))
        return HAL_ERROR;

    HAL_StatusTypeDef status = Flash_ProgramBytes(USER_FLASH_SIGNATURE, signature,
                                                sizeof(signature));
    if (status == HAL_OK &&
        memcmp((const void *)USER_FLASH_SIGNATURE, signature, sizeof(signature)) != 0)
        status = HAL_ERROR;
    return status;
}

/* Called before the scheduler. Only RDP0 -> RDP1 is ever requested.
 * All other encodings already represent RDP1 or RDP2; leave them intact. */
static HAL_StatusTypeDef EnsureRdpLevel1(void) {
    const uint32_t originalOptions = FLASH->OPTR;
    if ((originalOptions & FLASH_OPTR_RDP) != OB_RDP_LEVEL_0) return HAL_OK;
    if (!Flash_LayoutSupported()) return HAL_ERROR;

    HAL_StatusTypeDef status = Flash_Prepare();
    if (status != HAL_OK) return status;
    status = HAL_FLASH_OB_Unlock();
    if (status == HAL_OK) {
        FLASH_OBProgramInitTypeDef options = {0};
        options.OptionType = OPTIONBYTE_RDP;
        options.RDPLevel = OB_RDP_LEVEL_1;
        HAL_IWDG_Refresh(&hiwdg);
        status = HAL_FLASHEx_OBProgram(&options);
        if (status == HAL_OK) {
            /* This checks the programmed register image, not activation.
             * Protection becomes active only after option-byte reload. */
            const uint32_t expectedOptions =
                (originalOptions & ~FLASH_OPTR_RDP) | OB_RDP_LEVEL_1;
            if (FLASH->OPTR != expectedOptions) {
                status = HAL_ERROR;
            } else {
                HAL_IWDG_Refresh(&hiwdg);
                status = HAL_FLASH_OB_Launch();
                /* A successful reload resets the MCU. Never report success
                 * if execution unexpectedly continues in this boot. */
                if (status == HAL_OK) status = HAL_ERROR;
            }
        }
    }
    /* Normally reached only on failure: do not leave programming unlocked. */
    HAL_StatusTypeDef optionLockStatus = HAL_FLASH_OB_Lock();
    HAL_StatusTypeDef flashLockStatus = HAL_FLASH_Lock();
    if (status == HAL_OK) status = optionLockStatus;
    if (status == HAL_OK) status = flashLockStatus;
    return status;
}

HAL_StatusTypeDef SetupFirmwareProtection(void) {
    HAL_StatusTypeDef status = EnsureFirmwareSignature();
    if (status != HAL_OK) return status;
    /* Also handles a reset/power interruption between signature programming
     * and RDP setup: an already valid signature must not skip RDP setup. */
    return EnsureRdpLevel1();
}

HAL_StatusTypeDef readFromInternalFlash(uint32_t address, void *data, size_t size) {
    if ((data == NULL) || !Flash_ReadRangeValid(address, size)) return HAL_ERROR;
    memcpy(data, (const void *)address, size);
    return HAL_OK;
}

/* All range APIs use an exclusive end address. */
uint8_t isFlashRangeEmpty(uint32_t start, uint32_t end) {
    if ((end <= start) || !Flash_ReadRangeValid(start, end - start)) return 0U;
    for (uint32_t p = start; p < end; ++p) {
        if (*(volatile const uint8_t *)p != 0xFFU) return 0U;
    }
    return 1U;
}

uint8_t isFlashPageEmpty(uint32_t address) {
    if ((address % FLASH_PAGE_SIZE) != 0U) return 0U;
    return isFlashRangeEmpty(address, address + FLASH_PAGE_SIZE);
}

HAL_StatusTypeDef formatDataWithCheck(uint32_t start, uint32_t end) {
    if ((end <= start) || (start % FLASH_PAGE_SIZE != 0U) ||
        (end % FLASH_PAGE_SIZE != 0U) ||
        !Flash_WriteRangeValid(start, end - start)) return HAL_ERROR;
    /* Erase the vector page first. A reset during update cannot boot the
     * partially received image. Even all-ones pages must have fresh ECC. */
    for (uint32_t p = start; p < end; p += FLASH_PAGE_SIZE) {
        HAL_IWDG_Refresh(&hiwdg);
        HAL_StatusTypeDef status = eraseFlashPage(p);
        if (status != HAL_OK) return status;
    }
    return HAL_OK;
}

uint8_t FirmwareVectorsValid(uint32_t stack, uint32_t reset, uint32_t imageSize) {
    uint8_t validStack = ((stack > 0x20000000U) && (stack <= 0x20050000U)) ||
                         ((stack > 0x10000000U) && (stack <= 0x10010000U));
    uint32_t entry = reset & ~1U;
    return validStack && ((stack & 7U) == 0U) && ((reset & 1U) != 0U) &&
           (imageSize >= 8U) && (imageSize <= USER_FLASH_LIMIT - USER_FLASH_START) &&
           (entry >= USER_FLASH_START + 8U) && (entry < USER_FLASH_START + imageSize);
}

uint8_t FirmwareIsBootable(void) {
    return FirmwareVectorsValid(*(volatile uint32_t *)USER_FLASH_START,
        *(volatile uint32_t *)(USER_FLASH_START + 4U), USER_FLASH_LIMIT - USER_FLASH_START);
}





uint16_t ModbusDATA[5000];

extern IWDG_HandleTypeDef hiwdg;
/* Update state is owned exclusively by TaskModbusSlave. */
static uint16_t command;
static uint8_t erased;
static uint8_t active;
static uint8_t resetPending;
static uint32_t expectedBytes;
static uint32_t receivedBytes;
static uint8_t vectorBytes[8];
static uint8_t pendingWord[8];
static uint32_t pendingCount;
static uint32_t writeAddress;

static uint8_t UpdateFail(void) {
    active = 0U;
    erased = 0U;
    command = 0U;
    ModbusDATA[500] = 0U;
    return EXC_EXECUTE;
}

uint8_t BootloaderReadRequest(void) {
    if ((command == UPDATE_FW_COMMAND) && !erased) {
        active = 0U;
        if (formatDataWithCheck(USER_FLASH_START, USER_FLASH_LIMIT) != HAL_OK)
            return UpdateFail();
        erased = 1U;
        ModbusDATA[500] = UPDATE_FW_COMMAND;
    }
    return 0U;
}

uint8_t BootloaderCommand(uint16_t value) {
    if (value == UPDATE_FW_COMMAND) {
        command = value;
        active = 0U;
        erased = 0U;
        resetPending = 0U;
        ModbusDATA[500] = 0U;
        return 0U;
    }
    if (value == UPDATE_FW_COMMAND_READY) {
        if (!erased || active) return EXC_EXECUTE;
        command = value;
        return 0U;
    }
    if (value == UPDATE_FW_COMMAND_DONE) {
        uint32_t stack, entry;
        if (!active || receivedBytes != expectedBytes) return UpdateFail();
        memcpy(&stack, vectorBytes, 4U);
        memcpy(&entry, vectorBytes + 4U, 4U);
        if (!FirmwareVectorsValid(stack, entry, expectedBytes)) return UpdateFail();
        if (pendingCount != 0U &&
            writeToInternalFlash(writeAddress, pendingWord, pendingCount) != HAL_OK)
            return UpdateFail();
        /* Publish the initial vector doubleword last, after every other byte
         * has been programmed and read back. No reset on failed completion. */
        if (writeToInternalFlash(USER_FLASH_START, vectorBytes, 8U) != HAL_OK)
            return UpdateFail();
        active = 0U;
        erased = 0U;
        resetPending = 1U;
        return 0U;
    }
    return EXC_REGS_QUANT;
}

uint8_t BootloaderRegisters(uint16_t address, const uint16_t *regs, uint16_t count) {
    if (address == 1000U) {
        if ((count != 4U) || !erased || active || command != UPDATE_FW_COMMAND_READY)
            return EXC_EXECUTE;
        expectedBytes = ((uint32_t)regs[0] << 16) | regs[1];
        /* regs[2:3] is legacy wordSize; its unit is not specified by this
         * repository. byteSize is the authoritative bound. */
        if ((expectedBytes < 8U) || expectedBytes > USER_FLASH_LIMIT - USER_FLASH_START)
            return UpdateFail();
        receivedBytes = 0U;
        pendingCount = 0U;
        writeAddress = USER_FLASH_START + 8U;
        memset(vectorBytes, 0xFF, sizeof(vectorBytes));
        memset(pendingWord, 0xFF, sizeof(pendingWord));
        active = 1U;
        command = UPDATE_FW_UPLODING;
    } else if (address == 2000U) {
        if (!active || receivedBytes >= expectedBytes) return EXC_EXECUTE;
        uint32_t countBytes = (uint32_t)count * 2U;
        uint32_t remaining = expectedBytes - receivedBytes;
        /* Permit only the unused high byte of the final odd-length register. */
        if (countBytes > ((remaining + 1U) & ~1U)) return UpdateFail();
        if (countBytes > remaining) countBytes = remaining;
        for (uint32_t i = 0U; i < countBytes; ++i) {
            uint8_t value = (uint8_t)(regs[i / 2U] >> ((i % 2U) * 8U));
            if (receivedBytes < 8U) {
                vectorBytes[receivedBytes] = value;
            } else {
                pendingWord[pendingCount++] = value;
                if (pendingCount == 8U) {
                    if (writeToInternalFlash(writeAddress, pendingWord, 8U) != HAL_OK)
                        return UpdateFail();
                    writeAddress += 8U;
                    pendingCount = 0U;
                    memset(pendingWord, 0xFF, sizeof(pendingWord));
                }
            }
            ++receivedBytes;
        }
        HAL_IWDG_Refresh(&hiwdg);
    }
    return 0U;
}

void BootloaderAfterReply(void) {
    if (resetPending) {
        HAL_IWDG_Refresh(&hiwdg);
        NVIC_SystemReset();
    }
}


static uint8_t last_exception;
static void buildException(uint8_t error, modbusHandler_t *h) {(void)h;last_exception=error;}
static void sendTxBuffer(modbusHandler_t *h) {(void)h;}
int8_t process_FC16(modbusHandler_t *modH) {
    uint16_t address = word(modH->u8Buffer[ADD_HI], modH->u8Buffer[ADD_LO]);
    uint16_t count = word(modH->u8Buffer[NB_HI], modH->u8Buffer[NB_LO]);
    for (uint16_t i = 0U; i < count; ++i) {
        modH->u16regs[address + i] = word(modH->u8Buffer[7U + i * 2U],
                                          modH->u8Buffer[8U + i * 2U]);
    }
    uint8_t error = BootloaderRegisters(address, &modH->u16regs[address], count);
    if (error != 0U) {
        buildException(error, modH);
        sendTxBuffer(modH);
        return -1;
    }
    modH->u8BufferSize = RESPONSE_SIZE;
    sendTxBuffer(modH);
    return RESPONSE_SIZE + CHECKSUM_SIZE;
}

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
