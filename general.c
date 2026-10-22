/*
 * (c) UQLX - see COPYRIGHT
 */

// memory access and addressing modes for slow emulation engine
// hw access for slow and fast versions

// want globally visible definitions and little inlining
#define vml
#define STATIC
#define INLINE

#include "QL68000.h"
#include "sqlux_bdi.h"
#include "dummies.h"
#include "unixstuff.h"
#include "SDL2screen.h"
#include "QL_sound.h"
#include "QL_screen.h"

#ifdef NEXTP8
#include "nextp8.h"
#include "sdspi.h"
#include "p8audio_verilated.h"
#include "uart.h"
#include "i2c_rtc.h"
#include "esp8266_model.h"
#include "emulator_options.h"
#endif

#ifdef PROFILER
#include "profiler/profiler_cost_model.h"
#endif

#include <signal.h>
#include <time.h>
#include <assert.h>

#include "sqlux_debug.h"

void debug(char *);
void debug2(char *, long);

extern void vmMarkScreen(uw32 /*addr*/);
extern bool asyncTrace;

#ifdef DEBUG
int trace_rts = 0;
#endif

inline void REGP1 WriteHWByte(aw32 addr, aw8 d);
inline rw8 REGP1 ReadHWByte(aw32 addr);
rw16 ReadHWWord(aw32 addr);
void WriteHWWord(aw32 addr, aw16 d);

#include "memaccess.h"
#include "mmodes.h"

INLINE rw32 GetEA_m2(ashort) AREGP;
INLINE rw32 GetEA_m5(ashort) AREGP;
INLINE rw32 GetEA_m6(ashort) AREGP;
INLINE rw32 GetEA_m7(ashort) AREGP;
INLINE rw32 GetEA_mBad(ashort) AREGP;
rw32 (*GetEA[8])(ashort) /*AREGP*/ = { GetEA_mBad, GetEA_mBad, GetEA_m2,
				       GetEA_mBad, GetEA_mBad, GetEA_m5,
				       GetEA_m6,   GetEA_m7 };

INLINE rw8 GetFromEA_b_m0(void);
INLINE rw8 GetFromEA_b_mBad(void);
INLINE rw8 GetFromEA_b_m2(void);
INLINE rw8 GetFromEA_b_m3(void);
INLINE rw8 GetFromEA_b_m4(void);
INLINE rw8 GetFromEA_b_m5(void);
INLINE rw8 GetFromEA_b_m6(void);
INLINE rw8 GetFromEA_b_m7(void);
rw8 (*GetFromEA_b[8])(void) = { GetFromEA_b_m0, GetFromEA_b_mBad,
				GetFromEA_b_m2, GetFromEA_b_m3,
				GetFromEA_b_m4, GetFromEA_b_m5,
				GetFromEA_b_m6, GetFromEA_b_m7 };

INLINE rw16 GetFromEA_w_m0(void);
INLINE rw16 GetFromEA_w_m1(void);
INLINE rw16 GetFromEA_w_m2(void);
INLINE rw16 GetFromEA_w_m3(void);
INLINE rw16 GetFromEA_w_m4(void);
INLINE rw16 GetFromEA_w_m5(void);
INLINE rw16 GetFromEA_w_m6(void);
INLINE rw16 GetFromEA_w_m7(void);
rw16 (*GetFromEA_w[8])(void) = { GetFromEA_w_m0, GetFromEA_w_m1, GetFromEA_w_m2,
				 GetFromEA_w_m3, GetFromEA_w_m4, GetFromEA_w_m5,
				 GetFromEA_w_m6, GetFromEA_w_m7 };

INLINE rw32 GetFromEA_l_m0(void);
INLINE rw32 GetFromEA_l_m1(void);
INLINE rw32 GetFromEA_l_m2(void);
INLINE rw32 GetFromEA_l_m3(void);
INLINE rw32 GetFromEA_l_m4(void);
INLINE rw32 GetFromEA_l_m5(void);
INLINE rw32 GetFromEA_l_m6(void);
INLINE rw32 GetFromEA_l_m7(void);
rw32 (*GetFromEA_l[8])(void) = { GetFromEA_l_m0, GetFromEA_l_m1, GetFromEA_l_m2,
				 GetFromEA_l_m3, GetFromEA_l_m4, GetFromEA_l_m5,
				 GetFromEA_l_m6, GetFromEA_l_m7 };

INLINE void PutToEA_b_m0(ashort, aw8) AREGP;
INLINE void PutToEA_b_mBad(ashort, aw8) AREGP;
INLINE void PutToEA_b_m2(ashort, aw8) AREGP;
INLINE void PutToEA_b_m3(ashort, aw8) AREGP;
INLINE void PutToEA_b_m4(ashort, aw8) AREGP;
INLINE void PutToEA_b_m5(ashort, aw8) AREGP;
INLINE void PutToEA_b_m6(ashort, aw8) AREGP;
INLINE void PutToEA_b_m7(ashort, aw8) AREGP;
void (*PutToEA_b[8])(ashort, aw8) /*REGP2*/ = { PutToEA_b_m0, PutToEA_b_mBad,
						PutToEA_b_m2, PutToEA_b_m3,
						PutToEA_b_m4, PutToEA_b_m5,
						PutToEA_b_m6, PutToEA_b_m7 };

INLINE void PutToEA_w_m0(ashort, aw16) AREGP;
INLINE void PutToEA_w_m1(ashort, aw16) AREGP;
INLINE void PutToEA_w_m2(ashort, aw16) AREGP;
INLINE void PutToEA_w_m3(ashort, aw16) AREGP;
INLINE void PutToEA_w_m4(ashort, aw16) AREGP;
INLINE void PutToEA_w_m5(ashort, aw16) AREGP;
INLINE void PutToEA_w_m6(ashort, aw16) AREGP;
INLINE void PutToEA_w_m7(ashort, aw16) AREGP;
void (*PutToEA_w[8])(ashort, aw16) /*REGP2*/ = { PutToEA_w_m0, PutToEA_w_m1,
						 PutToEA_w_m2, PutToEA_w_m3,
						 PutToEA_w_m4, PutToEA_w_m5,
						 PutToEA_w_m6, PutToEA_w_m7 };

INLINE void PutToEA_l_m0(ashort, aw32) AREGP;
INLINE void PutToEA_l_m1(ashort, aw32) AREGP;
INLINE void PutToEA_l_m2(ashort, aw32) AREGP;
INLINE void PutToEA_l_m3(ashort, aw32) AREGP;
INLINE void PutToEA_l_m4(ashort, aw32) AREGP;
INLINE void PutToEA_l_m5(ashort, aw32) AREGP;
INLINE void PutToEA_l_m6(ashort, aw32) AREGP;
INLINE void PutToEA_l_m7(ashort, aw32) AREGP;
void (*PutToEA_l[8])(ashort, aw32) /*REGP2*/ = { PutToEA_l_m0, PutToEA_l_m1,
						 PutToEA_l_m2, PutToEA_l_m3,
						 PutToEA_l_m4, PutToEA_l_m5,
						 PutToEA_l_m6, PutToEA_l_m7 };

#ifdef DEBUG
#define TRR                                                                    \
	{                                                                      \
		trace_rts = 20;                                                \
	}
#else
#define TRR
#endif

#ifdef NEXTP8
UART_t *uart = NULL;
UART_t *uart2 = NULL;
ESP8266_t *esp8266 = NULL;
static uint8_t esp_data_latch = 0;
static uint8_t esp_ctrl_prev = 0;
static uint16_t debug_reg_hi = 0;
static uint16_t debug_reg_lo = 0;
static uint8_t last_post_code = 0;

void UART_TickAndReceive(int cycles)
{
	if (uart == NULL) {
		uart = UART_Create();
		uart2 = UART_Create();
		esp8266 = ESP8266_Create();
	}
	if (cycles > 1) cycles *= UART_GetSpeed(uart);
	for (int i=0;i<cycles;++i) {
		UART_Tick(uart);
        UART_Tick(uart2);
        UART_SetRx(uart2, UART_GetTx(uart));
		if (UART_GetDataReady(uart2)) {
			UART_SetRead(uart2, 1);
			UART_Tick(uart2);
			char c = UART_GetDataOut(uart2);
#ifdef __WIN32__
			putchar(c);
			fflush(stdout);
#else
			(void) write(STDOUT_FILENO, &c, 1);
#endif
			UART_SetRead(uart2, 0);
			UART_Tick(uart2);
		}
	}
}
#endif

w8 ReadRTClock(w32 addr)
{
	w32 t;
	GetDateTime(&t);
	/*  t-=qlClock; */
	while (addr++ < 0x18003l)
		t >>= 8;
	prep_rtc_emu();
	return (w8)t;
}

void FrameInt(void)
{
	if ((intReg & 8) != 0) /* controlla che sia abilitato */
	{
		theInt = 8;
		intReg ^= 8;
		pendingInterrupt = 2;
		*((uw8 *)memBase + 0x280a0l) = 16;
		extraFlag = true;
		nInst2 = nInst;
		nInst = 0;
	}
}

inline void REGP1 WriteInt(aw8 d)
{
	intReg = d;
}

w8 IntRead(void)
{
	register w8 t;

	t = theInt;
	theInt = 0;
	return t;
}

static int ipc_wait = 1;
static int ipc_rcvd = 1;
static int ipc_previous = 0x10;
static int ipc_return;
static int ipc_count = 0;
static int ipc_return;
static uint32_t ipc_read;

void ipc_exec(int command)
{
	DEBUG_PRINT("IPC previous %x cmd: %x\n", ipc_previous, command);

	switch(command) {
	case 0x01:
		ipc_return = 0;
		ipc_count = 8;
		break;
	case 0x08:
		ipc_return = 0x1039;
		ipc_count = 16;
	case 0x0d:
		ipc_wait = 1;
		break;
	case 0x10: // Dummy
		break;
	default:
		ipc_return = 0;
		ipc_count = 4;
		break;
	}

	ipc_previous = command;

}

void ipc_write(uint8_t d)
{
	int command;

	DEBUG_PRINT("ipc_write %x\n", d);
	if (ipc_wait) {
		if ((d & 0x0c) == 0x0c) {
			ipc_rcvd <<= 1;
			if (d == 0x0c) {
				ipc_rcvd |= 0;
			} else {
				ipc_rcvd |= 1;
			}
			DEBUG_PRINT("ipc_rcvd %x\n", ipc_rcvd);
			if (ipc_rcvd & 0x10) {
				command = ipc_rcvd & 0x0f;
				ipc_rcvd = 1;
				ipc_wait = 0;
				ipc_exec(command);
			}
		}
	} else {
		DEBUG_PRINT("result read %x\n", d);
		ipc_read = 0;
		ipc_count--;

		if (ipc_return & (1 << ipc_count)) {
			ipc_read |= 0x80;
		}
		ipc_read <<= 8;
		ipc_read |= 0xa50000;

		if (ipc_count == 0) {
			ipc_wait = 1;
		}
	}
}

void WriteHWByte(aw32 addr, aw8 d)
{
	/*
	if (!(addr >= _DA_MEMORY_BASE && addr < _DA_MEMORY_BASE + _DA_MEMORY_SIZE) &&
        !(addr >= _FRAME_BUFFER_BASE && addr < _FRAME_BUFFER_BASE + _FRAME_BUFFER_SIZE) &&
		!(addr >= _FRAME_BUFFER1_BASE && addr < _FRAME_BUFFER1_BASE + _FRAME_BUFFER_SIZE) &&
		!(addr >= _FRAME_BUFFER2_BASE && addr < _FRAME_BUFFER2_BASE + _FRAME_BUFFER_SIZE))
		printf("write HWreg at %x val=%x\n",addr,d);
		*/

	switch (addr) {
#ifdef NEXTP8
	case _POST_CODE:
		printf("POST: %u [pc=0x%lx]\n", d, (unsigned long)((Ptr)pc - (Ptr)memBase - 2));
		last_post_code = d;
		break;
	case _VFRONTREQ:
		//printf("VFRONTREQ: %d\n", d);
		vfrontreq = d & 1;
		break;
	case _VBLANK_INTR_CTRL:
		vblank_intr_enable = d & 1;
		// Clear pending VBLANK interrupt
		pendingInterrupt = 0; extraFlag = true;
		break;
	case _SDSPI_CHIP_SELECT:
		SDSPI_SetChipSelect(d);
		break;
	case _SDSPI_DATA_IN:
		SDSPI_SetDataIn(d);
		break;
	case _SDSPI_DIVIDER:
		SDSPI_SetDivider(d);
		break;
	case _SDSPI_WRITE_ENABLE:
		SDSPI_SetWriteEnable(d);
		break;
	case _UART_CTRL:
		UART_TickAndReceive(1);
		UART_SetControl(uart, d);
		UART_TickAndReceive(1);
		break;
	case _UART_DATA:
		UART_TickAndReceive(1);
		UART_SetDataIn(uart, d);
		UART_TickAndReceive(12);
		break;
	case _ESP_CTRL:
		// ESP8266 control register - detect write strobe rising edge
		if (esp8266) {
			// Check for rising edge of bit 0 (write strobe)
			if ((d & 1) && !(esp_ctrl_prev & 1)) {
				// Write strobe 0→1 transition - send latched data
				ESP8266_ProcessUARTByte(esp8266, esp_data_latch);
			}
		}
		esp_ctrl_prev = d;
		break;
	case _ESP_DATA:
		// Latch data byte for ESP8266 UART
		esp_data_latch = d;
		break;
	case _ESP_BAUD_DIV:
		// Baud rate divisor for ESP8266 UART
		// For now, we'll ignore this and use default baud rate
		break;
	case _I2C_DATA:
		i2c_rtc_write_data(d);
		break;
	case _I2C_CTRL:
		i2c_rtc_write_ctrl(d);
		break;
	case _OVERLAY_CONTROL:
		overlay_control = d;
		break;
	case _SCREEN_TRANSFORM:
		screen_transform = d;
		break;
	case _HIGH_COLOUR_MODE:
		high_colour_mode = d;
		break;
	case _RESET_REQ:
		printf("RESET_REQ: 0x%02x [pc=0x%lx]\n", d & 0xff, (unsigned long)((Ptr)pc - (Ptr)memBase - 2));
		if ((d & 0xff) == 0xff) {
			extern bool exit_on_cpu_disable;
			if (exit_on_cpu_disable) {
				printf("CPU disabled - shutdown requested by application\n");
				cleanup(0);
			} else {
				printf("CPU disabled (exit on CPU disable is disabled)\n");
			}
		}
		break;
	case _MOUSE_BUTTONS_LATCHED:
		sdl_mouse_buttons_latched &= ~d;
		break;
	case _JOYSTICK0_LATCHED:
		joy_latched[0] &= ~d;
		break;
	case _JOYSTICK1_LATCHED:
		joy_latched[1] &= ~d;
		break;
	case _P8AUDIO_HWFX40:
	case _P8AUDIO_HWFX41:
	case _P8AUDIO_HWFX42:
	case _P8AUDIO_HWFX43:
		p8audio_verilated_mmio_write((uint8_t)(addr - _P8AUDIO_BASE), d);
		break;
#else
	case 0x018063: /* Display control */
		SetDisplay(d, true);
	case 0x018000:
	case 0x018001:
		/* ignore write to real-time clock registers */
	case 0x018023:
		/* ignore write to no reg */
		break;
	case 0x018002:
		if (d != 16) {
			debug2("Write to transmit control >", d);
			debug2("at pc-2 ", (Ptr)pc - (Ptr)memBase - 2);
			/*TRR;*/
		}
		break;
	case 0x018003:
		DEBUG_PRINT("Write to IPC link > %d\n", d);
		DEBUG_PRINT("at (PC-2) %8.8lx\n", (Ptr)pc - (Ptr)memBase - 2);
		ipc_write(d);
		break;
	case 0x018020:
		WriteMdvControl(d); /*TRR;*/
		break;
	case 0x018021:
		WriteInt(d);
		break;
	case 0x018022:
		debug2("Write to MDV/RS232 data >", d); /*TRR;*/
		break;
	case 0x018100:
		SQLUXBDISelect(d);
		break;
	case 0x018101:
		SQLUXBDICommand(d);
		break;
	case 0x018103:
		SQLUXBDIDataWrite(d);
		break;
#endif
	default:
#ifdef NEXTP8
		if (addr >= _DA_MEMORY_BASE && addr < _DA_MEMORY_BASE + _DA_MEMORY_SIZE) {
			if ((addr & 1) == 0)
				da_memory[addr >> 1] = (da_memory[addr >> 1] & 0xff) | (d << 8);
			else
				da_memory[addr >> 1] = (da_memory[addr >> 1] & 0xff00) | d;
			return;
		}
		if (addr >= _BACK_BUFFER_BASE && addr < _BACK_BUFFER_BASE + _FRAME_BUFFER_SIZE) {
			frameBuffer[1-vfront][addr - _BACK_BUFFER_BASE] = d;
			return;
		}
		if (addr >= _FRONT_BUFFER_BASE && addr < _FRONT_BUFFER_BASE + _FRAME_BUFFER_SIZE) {
			frameBuffer[vfront][addr - _FRONT_BUFFER_BASE] = d;
			return;
		}
		if (addr >= _OVERLAY_BACK_BUFFER_BASE && addr < _OVERLAY_BACK_BUFFER_BASE + _FRAME_BUFFER_SIZE) {
			overlayBuffer[1-vfront][addr - _OVERLAY_BACK_BUFFER_BASE] = d;
			return;
		}
		if (addr >= _OVERLAY_FRONT_BUFFER_BASE && addr < _OVERLAY_FRONT_BUFFER_BASE + _FRAME_BUFFER_SIZE) {
			overlayBuffer[vfront][addr - _OVERLAY_FRONT_BUFFER_BASE] = d;
			return;
		}
		if (addr >= _PALETTE_BASE && addr < _PALETTE_BASE + _PALETTE_SIZE * 2) {
			int bank = (addr & 0x10) ? vfront : (1 - vfront);
			screenPalette[bank][addr & 0x0F] = d;
			return;
		}
		if (addr >= _SECONDARY_PALETTE_BASE && addr < _SECONDARY_PALETTE_BASE + _PALETTE_SIZE) {
			secondaryPalette[1 - vfront][addr - _SECONDARY_PALETTE_BASE] = d;
			return;
		}
		if (addr >= _HIGH_COLOUR_BITFIELD_BASE && addr < _HIGH_COLOUR_BITFIELD_BASE + _PALETTE_SIZE) {
			highColourBitfield[1 - vfront][addr - _HIGH_COLOUR_BITFIELD_BASE] = d;
			return;
		}
		if (addr >= _KEYBOARD_MATRIX_LATCHED &&
			addr < _KEYBOARD_MATRIX_LATCHED + 0x20) {
			sdl_keyrow_latched[addr - _KEYBOARD_MATRIX_LATCHED] &= ~d;
			return;
		}
#endif
		debug2("Write to HW register ", addr);
		debug2("at (PC-2) ", (Ptr)pc - (Ptr)memBase - 2);
		/*TRR;*/
		break;
	}
}

uint64_t nanotime;

rw8 ReadHWByte(aw32 addr)
{
	int res = 0;
	struct timespec timer;
	uint8_t ret_byte;

	//printf("read HWreg %x, ",addr);

	switch (addr) {
#ifdef NEXTP8
	case _HW_VERSION_HI:
		return 0x00;  /* API_VERSION */
	case _HW_VERSION_HI + 1:
		return 0x00;  /* MAJOR_VERSION */
	case _HW_VERSION_LO:
		return 0x01;  /* MINOR_VERSION */
	case _HW_VERSION_LO + 1:
		return patch_version;  /* PATCH_VERSION */
	case _VFRONT:
		//printf("VFRONT: %d\n", vfront);
		return vfront;
	case _SDSPI_DATA_OUT:
		return SDSPI_GetDataOut();
	case _SDSPI_READY:
		return SDSPI_GetReady();
	case _UART_CTRL: {
		UART_TickAndReceive(1);
		uint8_t ret = UART_GetControl(uart);
		UART_TickAndReceive(1);
		return ret;
	}
	case _UART_DATA: {
		UART_TickAndReceive(1);
		uint8_t ret = UART_GetDataOut(uart);
		UART_TickAndReceive(1);
		return ret;
	}
	case _ESP_CTRL: {
		// ESP8266 control register - return ready flags
		uint8_t ctrl = 0;
		if (esp8266) {
			// Bit 0: Data ready (data available to read)
			if (ESP8266_TXDataAvailable(esp8266) > 0) {
				ctrl |= 1;
			}
			// Bit 1: Ready (can accept write)
			ctrl |= 2;  // Always ready for now
		}
		return ctrl;
	}
	case _ESP_DATA: {
		// Read byte from ESP8266 UART
		uint8_t ret = 0;
		if (esp8266) {
			int byte = ESP8266_GetUARTByte(esp8266);
			if (byte >= 0) {
				ret = (uint8_t)byte;
			}
		}
		return ret;
	}
	case _ESP_BAUD_DIV:
		// Return current baud divisor (default 115200)
		return 0;
	case _I2C_DATA:
		return i2c_rtc_read_data();
	case _I2C_STATUS:
		return i2c_rtc_read_status();
	case _OVERLAY_CONTROL:
		return overlay_control;
	case _SCREEN_TRANSFORM:
		return screen_transform;
	case _HIGH_COLOUR_MODE:
		return high_colour_mode;
	case _JOYSTICK0:
		return joy_state[0];
	case _JOYSTICK1:
		return joy_state[1];
	case _JOYSTICK0_LATCHED:
		return joy_latched[0];
	case _JOYSTICK1_LATCHED:
		return joy_latched[1];
#else
	case 0x018000: /* Read from real-time clock */
	case 0x018001:
	case 0x018002:
	case 0x018003:
		return res = ReadRTClock(addr);
	case 0x018020:
		debug("Read from MDV/RS232 status");
		debug2("PC-2=", (Ptr)pc - (Ptr)memBase - 2);
		//DEBUG_PRINT("020 read %x\n", m68k_get_reg(NULL, M68K_REG_PC));
		if (ipc_read) {
			ret_byte = ipc_read & 0xff;
			ipc_read >>= 8;
			if (ipc_read == 0xa5) {
				ipc_read = 0;
			}
			DEBUG_PRINT("020 ret_byte %x\n", ret_byte);
			return ret_byte;
		}
		return 2;
		break;
	case 0x018021:
		/*printf("reading $18021 at pc=%x\n",(Ptr)pc-(Ptr)memBase-2);*/
		res = IntRead();
	case 0x018022: /*debug("Read from MDV track 1");*/
		break;
	case 0x018023: /*debug("Read from MDV track 2");*/
		break;
	case 0x018102:
		res = SQLUXBDIStatus();
		break;
	case 0x018103:
		res = SQLUXBDIDataRead();
		break;
#ifndef WINXP_COMPAT
	case 0x01C060:
		/* trigger nanotime update */
		clock_gettime(CLOCK_MONOTONIC, &timer);
		nanotime = timer.tv_sec * 1000000000 + timer.tv_nsec;
		nanotime /= 25;
		nanotime &= 0xFFFFFFFF;
		return (nanotime & 0xFF000000) >> 24;
		break;
	case 0x01C061:
		return (nanotime & 0x00FF0000) >> 16;
		break;
	case 0x01C062:
		return (nanotime & 0x0000FF00) >> 8;
		break;
	case 0x01C063:
		return (nanotime & 0xFF);
		break;
#endif
#endif
	default:
#ifdef NEXTP8
		if (addr >= _KEYBOARD_MATRIX &&
			addr < _KEYBOARD_MATRIX + 0x20) {
			// read from keyboard
			return sdl_keyrow[addr - _KEYBOARD_MATRIX];
		}
		if (addr >= _KEYBOARD_MATRIX_LATCHED &&
			addr < _KEYBOARD_MATRIX_LATCHED + 0x20) {
			return sdl_keyrow_latched[addr - _KEYBOARD_MATRIX_LATCHED];
		}
		if (addr == _MOUSE_BUTTONS) {
			return sdl_mouse_buttons;
		}
		if (addr == _MOUSE_BUTTONS_LATCHED) {
			return sdl_mouse_buttons_latched;
		}
		if (addr >= _DA_MEMORY_BASE && addr < _DA_MEMORY_BASE + _DA_MEMORY_SIZE) {
			if ((addr & 1) == 0)
				return da_memory[(addr - _DA_MEMORY_BASE) >> 1] >> 8;
			else
				return da_memory[(addr - _DA_MEMORY_BASE) >> 1] & 0xff;
		}
		if (addr >= _BACK_BUFFER_BASE && addr < _BACK_BUFFER_BASE + _FRAME_BUFFER_SIZE)
			return frameBuffer[1-vfront][addr - _BACK_BUFFER_BASE] & 0xff;
		if (addr >= _FRONT_BUFFER_BASE && addr < _FRONT_BUFFER_BASE + _FRAME_BUFFER_SIZE)
			return frameBuffer[vfront][addr - _FRONT_BUFFER_BASE] & 0xff;
		if (addr >= _OVERLAY_BACK_BUFFER_BASE && addr < _OVERLAY_BACK_BUFFER_BASE + 8192)
			return overlayBuffer[1-vfront][addr - _OVERLAY_BACK_BUFFER_BASE] & 0xff;
		if (addr >= _OVERLAY_FRONT_BUFFER_BASE && addr < _OVERLAY_FRONT_BUFFER_BASE + 8192)
			return overlayBuffer[vfront][addr - _OVERLAY_FRONT_BUFFER_BASE] & 0xff;
		if (addr >= _PALETTE_BASE && addr < _PALETTE_BASE + _PALETTE_SIZE * 2) {
			int bank = (addr & 0x10) ? vfront : (1 - vfront);
			return screenPalette[bank][addr & 0x0F] & 0xff;
		}
		if (addr >= _SECONDARY_PALETTE_BASE && addr < _SECONDARY_PALETTE_BASE + _PALETTE_SIZE)
			return secondaryPalette[1 - vfront][addr - _SECONDARY_PALETTE_BASE] & 0xff;
		if (addr >= _HIGH_COLOUR_BITFIELD_BASE && addr < _HIGH_COLOUR_BITFIELD_BASE + _PALETTE_SIZE)
			return highColourBitfield[1 - vfront][addr - _HIGH_COLOUR_BITFIELD_BASE] & 0xff;
		if (addr >= _P8AUDIO_BASE && addr < _P8AUDIO_BASE + 0x100) {
			if (addr >= _P8AUDIO_STAT46 && addr <= _P8AUDIO_STAT57 + 1) {
				uint16_t w = p8audio_verilated_mmio_read(
					(uint8_t)((addr & ~1u) - _P8AUDIO_BASE));
				return (addr & 1u) ? (w & 0xFF) : ((w >> 8) & 0xFF);
			}
			return 0;
		}
#endif
		debug2("Read from HW register ", addr);
		debug2("at (PC-2) ", (Ptr)pc - (Ptr)memBase - 2);
		break;
	}
	/*printf("result %x \n",res);*/
	return res;
}

static uint64_t utimer_latched = 0;
static unsigned utimer_last_slice = 3;

uint64_t GetUserTimer(void)
{
#ifdef PROFILER
	// Use profiler cycle count for deterministic timing
	return Profiler_CyclesToMicroseconds(Profiler_GetCycleCount());
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec * UINT64_C(1000000) + ts.tv_nsec / UINT64_C(1000);
#endif
}

rw16 ReadHWWord(aw32 addr)
{
	switch (addr) {
#ifdef NEXTP8
	case _DA_CONTROL:
		return da_address;
	case _UTIMER_1MHZ_6348: {
		utimer_latched = GetUserTimer();
		utimer_last_slice = 0;
		return (utimer_latched >> 48) & 0xffff;
	}
	case _UTIMER_1MHZ_4732: {
		if (utimer_last_slice != 0)
			utimer_latched = GetUserTimer();
		utimer_last_slice = 1;
		return (utimer_latched >> 32) & 0xffff;
	}
	case _UTIMER_1MHZ_3116: {
		if (utimer_last_slice != 1)
			utimer_latched = GetUserTimer();
		utimer_last_slice = 2;
		return (utimer_latched >> 16) & 0xffff;
	}
	case _UTIMER_1MHZ_1500: {
		if (utimer_last_slice != 2)
			utimer_latched = GetUserTimer();
		utimer_last_slice = 3;
		return utimer_latched & 0xffff;
	}
	case _P8AUDIO_VERSION:
		return P8AUDIO_VERSION;
	case _P8AUDIO_STAT46:
	case _P8AUDIO_STAT47:
	case _P8AUDIO_STAT48:
	case _P8AUDIO_STAT49:
	case _P8AUDIO_STAT50:
	case _P8AUDIO_STAT51:
	case _P8AUDIO_STAT52:
	case _P8AUDIO_STAT53:
	case _P8AUDIO_STAT54:
	case _P8AUDIO_STAT55:
	case _P8AUDIO_STAT56:
	case _P8AUDIO_STAT57:
		return p8audio_verilated_mmio_read((uint8_t)(addr - _P8AUDIO_BASE));
	case _MOUSE_X:
		return (uint16_t)sdl_mouse_x_accum;
	case _MOUSE_Y:
		return (uint16_t)sdl_mouse_y_accum;
	case _MOUSE_Z:
		return (uint16_t)sdl_mouse_z_accum;
	case _DEBUG_REG_HI:
		return debug_reg_hi;
	case _DEBUG_REG_LO:
		return debug_reg_lo;
	case _KEYBOARD_EVENT_QUEUE_HI:
		return key_queue_peek() >> 16;
	case _KEYBOARD_EVENT_QUEUE_LO:
		return key_queue_pop() & 0xffff;
#else
	case 0x018108:
		return SQLUXBDISizeHigh();
		break;
	case 0x01810A:
		return SQLUXBDISizeLow();
		break;
#endif
	default:
#ifdef NEXTP8
		if (addr >= _DA_MEMORY_BASE && addr < _DA_MEMORY_BASE + _DA_MEMORY_SIZE) {
#if __BYTE_ORDER == __BIG_ENDIAN
			return da_memory[(addr - _DA_MEMORY_BASE) >> 1];
#else
			return __builtin_bswap16(da_memory[(addr - _DA_MEMORY_BASE) >> 1]);
#endif
		}
#endif
		return ((w16)ReadHWByte(addr) << 8) | (uw8)ReadHWByte(addr + 1);
	}
}

void WriteHWWord(aw32 addr, aw16 d)
{
	if (!(addr >= _DA_MEMORY_BASE && addr < _DA_MEMORY_BASE + _DA_MEMORY_SIZE) &&
		!(addr >= _BACK_BUFFER_BASE && addr < _BACK_BUFFER_BASE + _FRAME_BUFFER_SIZE) &&
		!(addr >= _FRONT_BUFFER_BASE && addr < _FRONT_BUFFER_BASE + _FRAME_BUFFER_SIZE) &&
		!(addr >= _OVERLAY_BACK_BUFFER_BASE && addr < _OVERLAY_BACK_BUFFER_BASE + 8192) &&
		!(addr >= _OVERLAY_FRONT_BUFFER_BASE && addr < _OVERLAY_FRONT_BUFFER_BASE + 8192) &&
		!(addr >= _PALETTE_BASE && addr < _PALETTE_BASE + _PALETTE_SIZE * 2) &&
		!(addr >= _KEYBOARD_MATRIX_LATCHED && addr < _KEYBOARD_MATRIX_LATCHED + 0x20) &&
		addr != _JOYSTICK0_LATCHED && addr != _JOYSTICK1_LATCHED && addr != _MOUSE_BUTTONS_LATCHED)
		printf("WriteHWWord at 0x%lx val=0x%x [pc=0x%lx]\n", (unsigned long) addr, ((unsigned) d) & 0xffff, (unsigned long)((Ptr)pc - (Ptr)memBase - 2));
	switch (addr) {
#ifdef NEXTP8
	case _DA_CONTROL:
		da_start = d & 1;
		da_mono = (d >> 8) & 1;
		printf("da_start = %u da_mono = %u\n", da_start, da_mono);
		break;
	case _DA_PERIOD:
		da_period = d & 0xfff;
		printf("da_period = %u\n", da_period);
		break;
	case _P8AUDIO_CTRL:
	case _P8AUDIO_SFX_BASE_HI:
	case _P8AUDIO_SFX_BASE_LO:
	case _P8AUDIO_MUSIC_BASE_HI:
	case _P8AUDIO_MUSIC_BASE_LO:
	case _P8AUDIO_SFX_LEN:
	case _P8AUDIO_MUSIC_FADE:
	case _P8AUDIO_SFX_CMD:
	case _P8AUDIO_MUSIC_CMD:
	case _P8AUDIO_HWFX40:
	case _P8AUDIO_HWFX41:
	case _P8AUDIO_HWFX42:
	case _P8AUDIO_HWFX43:
		p8audio_verilated_mmio_write((uint8_t)(addr - _P8AUDIO_BASE), d);
		break;
	case _UART_BAUD_DIV:
		UART_TickAndReceive(1);
		UART_SetSpeed(uart, d);
		UART_SetSpeed(uart2, d);
		UART_TickAndReceive(1);
		break;
	case _DEBUG_REG_HI:
		debug_reg_hi = d;
		break;
	case _DEBUG_REG_LO:
		debug_reg_lo = d;
		break;
	case _KEYBOARD_EVENT_QUEUE_LO:
		key_queue_clear();
		break;
#else
	case 0x018104:
		SQLUXBDIAddressHigh(d);
		break;
	case 0x018106:
		SQLUXBDIAddressLow(d);
		break;
#endif
	default:
#ifdef NEXTP8
		if (addr >= _DA_MEMORY_BASE && addr < _DA_MEMORY_BASE + _DA_MEMORY_SIZE) {
#if __BYTE_ORDER == __BIG_ENDIAN
			da_memory[(addr - _DA_MEMORY_BASE) >> 1] = d;
#else
			da_memory[(addr - _DA_MEMORY_BASE) >> 1] = __builtin_bswap16(d);
#endif
			return;
		}
#endif
		WriteByte(addr, d >> 8);
		WriteByte(addr + 1, d & 255);
	}
}

aw32 ReadHWLong(aw32 addr)
{
	uint64_t nanotime;
	struct timespec timer;

	switch(addr) {
#ifndef NEXTP8
#ifndef WINXP_COMPAT
	case 0x01C060:
		clock_gettime(CLOCK_MONOTONIC, &timer);
		nanotime = timer.tv_sec * 1000000000 + timer.tv_nsec;
		nanotime /= 25;
		nanotime &= 0xFFFFFFFF;
		return nanotime;
		break;
#endif
#endif
	default:
		return ((w32)ReadWord(addr) << 16) | (uw16)ReadWord(addr + 2);
	}
}
