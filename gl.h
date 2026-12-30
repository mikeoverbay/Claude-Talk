// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// The few OpenGL functions that are needed, without any library.
#include <GL/gl.h>
typedef char GLchar;
#define GLF(X) \
    X(GLuint, CreateShader, (GLenum)) X(void, ShaderSource, (GLuint, GLsizei, const char* const*, const GLint*)) X(void, CompileShader, (GLuint)) X(void, GetShaderiv, (GLuint, GLenum, GLint*)) X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, char*)) \
    X(GLuint, CreateProgram, ()) X(void, AttachShader, (GLuint, GLuint)) X(void, LinkProgram, (GLuint)) X(void, GetProgramiv, (GLuint, GLenum, GLint*)) X(void, UseProgram, (GLuint)) X(GLint, GetUniformLocation, (GLuint, const char*)) \
    X(void, Uniform1i, (GLint, GLint)) X(void, Uniform2f, (GLint, GLfloat, GLfloat)) X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) X(void, ActiveTexture, (GLenum)) X(void, BlendEquation, (GLenum)) \
    X(void, GenVertexArrays, (GLsizei, GLuint*)) X(void, BindVertexArray, (GLuint)) X(void, GenBuffers, (GLsizei, GLuint*)) X(void, BindBuffer, (GLenum, GLuint)) X(void, BufferData, (GLenum, ptrdiff_t, const void*, GLenum)) \
    X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)) X(void, EnableVertexAttribArray, (GLuint)) X(void, VertexAttribDivisor, (GLuint, GLuint)) X(void, DrawArraysInstanced, (GLenum, GLint, GLsizei, GLsizei)) \
    X(void, GenFramebuffers, (GLsizei, GLuint*)) X(void, BindFramebuffer, (GLenum, GLuint)) X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))
#define X(r, n, a) static r(APIENTRY* gl##n) a;
GLF(X)
#undef X
[[noreturn]] static void fail(const std::string& what) { MessageBoxA(nullptr, what.c_str(), "Claude Talk", MB_ICONERROR); ExitProcess(1); }
static BOOL(WINAPI* swapInterval)(int) = nullptr;
static GLuint program(const char* v, const char* f) {
    GLuint p = glCreateProgram(); GLint ok; char log[2000]; const char* text[2] = { v, f };
    for (int i = 0; i < 2; i++) { GLuint s = glCreateShader(i ? 0x8B30 : 0x8B31); const char* src[2] = { "#version 330 core\n", text[i] }; glShaderSource(s, 2, src, nullptr); glCompileShader(s); glGetShaderiv(s, 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(s, 2000, nullptr, log); fail(std::string("Shader problem:\n") + log); } glAttachShader(p, s); }
    glLinkProgram(p); glGetProgramiv(p, 0x8B82, &ok); if (!ok) fail("Shader problem: the parts do not fit together."); return p;
}
static HGLRC startGL(HDC dc) {
    PIXELFORMATDESCRIPTOR p{ sizeof p, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 24 }; if (!SetPixelFormat(dc, ChoosePixelFormat(dc, &p), &p)) fail("Could not set up the window for OpenGL.");
    HGLRC rc = wglCreateContext(dc); if (!rc || !wglMakeCurrent(dc, rc)) fail("Could not start OpenGL.");
#define X(r, n, a) gl##n = (decltype(gl##n))wglGetProcAddress("gl" #n); if (!gl##n) fail("This graphics driver is too old: gl" #n " is missing.");
    GLF(X)
#undef X
    swapInterval = (BOOL(WINAPI*)(int))wglGetProcAddress("wglSwapIntervalEXT"); return rc;
}
