// For tests: where the program was when it crashed, was aborted or was stopped by the time limit (SIGTERM). Prints
// addresses; pc/run.sh turns them into names and lines
#include <signal.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ucontext.h>
extern unsigned int gNumPictures;
void StateLine();
void ScriptLines(); // Program.cpp
static char gCrashStack[65536];
static void
Crashed(int sig, siginfo_t *info, void *context)
{
	const greg_t *r = ((ucontext_t *)context)->uc_mcontext.gregs;
	char text[512];
	int n = snprintf(text, sizeof(text),
		"\nCRASH signal %d (%s) picture %u address %p eip %08x esp %08x ebp %08x eax %08x ebx %08x ecx %08x edx %08x esi %08x edi %08x\n",
		sig, strsignal(sig), gNumPictures, info->si_addr, r[REG_EIP], r[REG_ESP], r[REG_EBP], r[REG_EAX], r[REG_EBX],
		r[REG_ECX], r[REG_EDX], r[REG_ESI], r[REG_EDI]);
	if (write(1, text, n) < 0)
		_exit(98);
	// LCS_PEEK="*86e4b00+10:8 ..." : words of the memory at the end; * means: the address stands there
	for (const char *p = getenv(GAME_ENV "PEEK"); p && *p;) {
		char *e;
		bool deep = *p == '*';
		unsigned long a = strtoul(p + deep, &e, 16), add = 0, count = 8;
		if (*e == '+')
			add = strtoul(e + 1, &e, 16);
		if (*e == ':')
			count = strtoul(e + 1, &e, 10);
		if (deep)
			a = *(unsigned long *)a;
		n = snprintf(text, sizeof(text), "PEEK %08lx+%lx:", a, add);
		for (unsigned long i = 0; i < count && n < 480; i++)
			n += snprintf(text + n, sizeof(text) - n, " %08lx", ((unsigned long *)(a + add))[i]);
		text[n++] = '\n';
		if (write(1, text, n) < 0)
			break;
		p = *e == ' ' ? e + 1 : 0;
	}
	void *places[40];
	int num = backtrace(places, 40);
	for (int i = 0; i < num; i++) {
		n = snprintf(text, sizeof(text), "AT %p\n", places[i]);
		if (write(1, text, n) < 0)
			break;
	}
	if (sig == SIGTERM) {
		StateLine();
		ScriptLines();
	} // stopped by the time limit, not a crash
	_exit(99);
}
__attribute__((constructor(101))) static void
CrashInit() // before the constructors of the game
{
	void *first[2];
	backtrace(first, 2); // loads its library now
	stack_t stack = {};
	stack.ss_sp = gCrashStack;
	stack.ss_size = sizeof(gCrashStack);
	sigaltstack(&stack, 0);
	struct sigaction a = {};
	a.sa_sigaction = Crashed;
	a.sa_flags = SA_SIGINFO | SA_ONSTACK;
	const int signals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGTERM, SIGTRAP };
	for (unsigned i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
		sigaction(signals[i], &a, 0);
}
