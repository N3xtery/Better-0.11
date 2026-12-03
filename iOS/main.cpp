#include <substrate.h>
#include <mach-o/dyld.h>
#include <mach/mach.h>
#include <libkern/OSCacheControl.h>
#include <stdint.h>
#include <string>
#include <OpenGLES/ES2/gl.h>
#include "main.h"

static uintptr_t base = 0;
static void mprotectPatch(uintptr_t addr, void* patch, int size, bool flush) {
	uintptr_t targetAddr = base + addr;
	uintptr_t pageStart = targetAddr & ~0xFFFUL;
	vm_protect(mach_task_self(), (vm_address_t)pageStart, 0x2000, FALSE, VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
	memcpy((void*)targetAddr, patch, size);
	vm_protect(mach_task_self(), (vm_address_t)pageStart, 0x2000, FALSE, VM_PROT_READ | VM_PROT_EXECUTE);
	if (flush) sys_icache_invalidate((char*)targetAddr, size);
}

static void (*glParam)(GLenum, GLenum, GLint);
static void (*origGLImg)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
static void hookGLImg(GLenum t, GLint lvl, GLint ifmt, GLsizei w, GLsizei h, GLint b, GLenum fmt, GLenum type, const void* px) {
	origGLImg(t, lvl, ifmt, w, h, b, fmt, type, px);
	if (t == GL_TEXTURE_2D && lvl == 0 && ((w & (w - 1)) || (h & (h - 1)))) {
		glParam(t, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glParam(t, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glParam(t, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glParam(t, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}
}

void setup() {
	base = _dyld_get_image_vmaddr_slide(0);
	glParam = (void(*)(GLenum, GLenum, GLint))MSFindSymbol(NULL, "_glTexParameteri");
	MSHookFunction(MSFindSymbol(NULL, "_glTexImage2D"), (void*)hookGLImg, (void**)&origGLImg); // opengles 2 black fishing bobber fix

	{ // disabled telemetry, fixing the freezing on iOS 5.1.1
		uint32_t patch = 0xBF00BF00;
		mprotectPatch(0x13D50, &patch, 4, true);
	}
}