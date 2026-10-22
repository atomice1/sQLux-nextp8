#include <ftw.h>
#include <SDL.h>
#include <stdio.h>
#ifdef _WIN32
    #include <signal.h>
#else
    #include <sys/signal.h>
#endif
#include <unistd.h>

#include "debug.h"
#include "emudisk.h"
#include "emulator_init.h"
#include "emulator_options.h"
#include "p8audio_verilated.h"
#include "keyboard_verilated.h"
#include "QL_sound.h"
#include "SDL2screen.h"
#include "unixstuff.h"
#include "Xscreen.h"

#ifdef NEXTP8
#include "i2c_rtc.h"
#endif

#ifdef PROFILER
#include "profiler/profiler_api.h"
#endif

#if __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include "wasm_support.h"
#endif

extern void DumpState(void);
extern bool asyncTrace;
extern bool check_calling_convention;
extern bool exit_on_cpu_disable;
extern bool rom_write_protect;

static SDL_Thread *emuThread = NULL;

static int unlink_cb(const char *fpath, const struct stat *sb, int typeflag,
	      struct FTW *ftwbuf)
{
	int rv = remove(fpath);

	if (rv)
		perror(fpath);

	return rv;
}

static int rmrf(const char *path)
{
	return nftw(path, unlink_cb, 64, FTW_DEPTH | FTW_PHYS);
}

void CleanRAMDev()
{
    int i, j;

    for (i = 0; i < MAXDEV; i++) {
        if (qdevs[i].qname && strcmp(qdevs[i].qname, "RAM") == 0) {
            for (j = 0; j < 8; j++) {
                if ((qdevs[i].mountPoints[j] != NULL) &&
                    qdevs[i].clean[j]) {
                    if (V2) {
                        printf("Cleaning: %s\n", qdevs[i].mountPoints[j]);
                    }
                    rmrf(qdevs[i].mountPoints[j]);
                }
            }
            break;
        }
    }
}

void emu_shutdown()
{
    QLdone = 1;

    SDL_WaitThread(emuThread, NULL);

    QLSDLExit();

    CleanRAMDev();

#ifdef PROFILER
    Profiler_Shutdown();
#endif
}

void emu_loop() {
    static int init_done = 0;
    int boot_file_ready = 1;

#if __EMSCRIPTEN__
    if(!init_done) {
        boot_file_ready = wasm_does_boot_file_exist();
    }
#endif
    if(boot_file_ready && !init_done) {
#ifdef PROFILER
        Profiler_Initialize();
#endif
        emulatorInit();
        QLSDLScreen();
        initSound(emulatorOptionInt("sound"));
        p8audio_verilated_init();
        keyboard_verilated_init();
        emuThread = SDL_CreateThread(QLRun, "sQLux Emulator", NULL);
        init_done = 1;
    }
    if(init_done) {
        QLSDLProcessEvents();
    }
}

#ifdef __WIN32__
#include <windows.h>
static void reattach_console(void)
{
   // Will succeed if launched from console,
   // will fail if launched from GUI
   if (AttachConsole(ATTACH_PARENT_PROCESS))
   {
       freopen("CONIN$", "r", stdin);
       freopen("CONOUT$", "w", stdout);
       freopen("CONOUT$", "w", stderr);
   }
}
#endif

static void sighandler(int signo)
{
    printf("DumpState\n");
    fflush(stdout);
    DumpState();
}

static void sighandler2(int signo)
{
    printf("DumpState\n");
    fflush(stdout);
    DumpState();
    asyncTrace = true;
}

int main(int argc, char *argv[])
{
#if __EMSCRIPTEN__
    wasm_init_storage();
#endif
#ifdef __WIN32__
    // Display output if started from console
    if (!getenv("SQLUX_WIN_DISABLE_CONSOLE_OUTPUT"))
    {
    	reattach_console();
    }
#endif

    setvbuf(stdout, NULL, _IONBF, 0);

    // set the homedir for the OS first
    SetHome();

    emulatorOptionParse(argc, argv);

    // Set some things that used to be set as side effects
    const char *resString = emulatorOptionString("resolution");
    parse_screen(resString);
    verbose = emulatorOptionInt("verbose");

#ifdef NEXTP8
    // Enable calling convention checks if requested (command line or environment variable)
    // Environment variable SQLUX_CHECK_CALLING_CONVENTION can enable: 1=enable
    const char *check_cc_env = getenv("SQLUX_CHECK_CALLING_CONVENTION");
    if (check_cc_env && atoi(check_cc_env) != 0) {
        check_calling_convention = true;
        fprintf(stderr, "Calling convention checks enabled (from SQLUX_CHECK_CALLING_CONVENTION environment variable)\n");
    } else if (emulatorOptionFlag("check_calling_convention")) {
        check_calling_convention = true;
        fprintf(stderr, "Calling convention checks enabled at startup\n");
    }

    // Check exit_on_cpu_disable option (command line or environment variable)
    // Environment variable SQLUX_EXIT_ON_CPU_DISABLE can override: 0=disable, 1=enable
    const char *exit_on_cpu_disable_env = getenv("SQLUX_EXIT_ON_CPU_DISABLE");
    if (exit_on_cpu_disable_env) {
        exit_on_cpu_disable = (atoi(exit_on_cpu_disable_env) != 0);
        fprintf(stderr, "Exit on CPU disable %s (from SQLUX_EXIT_ON_CPU_DISABLE environment variable)\n",
                exit_on_cpu_disable ? "enabled" : "disabled");
    } else {
        exit_on_cpu_disable = (emulatorOptionInt("exit_on_cpu_disable") != 0);
        if (!exit_on_cpu_disable) {
            fprintf(stderr, "Exit on CPU disable disabled (from command line)\n");
        }
    }

    // Check rom_write_protect option
    rom_write_protect = (emulatorOptionInt("rom_write_protect") != 0);
    if (!rom_write_protect) {
        fprintf(stderr, "ROM write protection disabled (from command line)\n");
    }

    // Enable asyncTrace if requested
    if (emulatorOptionFlag("asynctrace")) {
        asyncTrace = true;
        fprintf(stderr, "AsyncTrace enabled at startup\n");
    }
#endif

    // setup the boot_cmd if needed
#ifndef NEXTP8
    const char *boot_cmd=emulatorOptionString("boot_cmd");
    if (strlen(boot_cmd)) {
        ux_boot = 2;
        int len = strlen(boot_cmd);
        ux_bname = (char *)malloc(len + 2);
        strncpy(ux_bname, boot_cmd, len + 2);
        ux_bname[len] = 0x0A;
        ux_bname[len + 1] = 0;
    }
#endif

    printf("set sighandler\n");
    fflush(stdout);
#ifdef _WIN32
    /* Signal handling not available on Windows */
#else
    struct sigaction act;
    memset(&act, 0, sizeof(act));
    act.sa_handler = sighandler;
    int ret = sigaction(SIGUSR1, &act, NULL);
    if (ret != 0)
        perror("sigaction");
    memset(&act, 0, sizeof(act));
    act.sa_handler = sighandler2;
    ret = sigaction(SIGUSR2, &act, NULL);
    if (ret != 0)
        perror("sigaction");
#endif

#if __EMSCRIPTEN__
    emscripten_set_main_loop(emu_loop, -1, 1);
#else
    emu_loop();
#endif

    emu_shutdown();

    return 0;
}
