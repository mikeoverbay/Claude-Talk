// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// Lines -> light. One picture of brightness only (small in memory), three smaller blurred copies for the glow, then coloured green.
#include <functional>
#include "gl.h"
#include "face.h"
struct Painter {
    std::function<void()> after; // draws on top, only for saved pictures
    GLuint lines = 0, blur = 0, mix = 0, vao = 0, vbo = 0, tex[7]{}, fbo[7]{}, outTex = 0, outFbo = 0; int w = 0, h = 0, tw[7]{}, th[7]{};
    void start() {
        lines = program(R"(layout(location=0) in vec4 e; layout(location=1) in vec4 s; uniform vec2 size; out vec2 q; flat out vec4 le; flat out vec3 ls; void main(){ vec2 d=e.zw-e.xy; float n=length(d); d/=max(n,1e-5); float r=s.x+3.; vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; q=(c.x<0.?e.xy-d*r:e.zw+d*r)+vec2(-d.y,d.x)*c.y*r; le=e; ls=s.xyz; gl_Position=vec4(q.x/size.x*2.-1.,1.-q.y/size.y*2.,0,1); })",
            R"(in vec2 q; flat in vec4 le; flat in vec3 ls; out float o; void main(){ vec2 a=q-le.xy,b=le.zw-le.xy; float t=clamp(dot(a,b)/max(dot(b,b),1e-6),0.,1.),d=length(a-b*t); o=mix(ls.y,ls.z,t)*(1.-smoothstep(ls.x-.6,ls.x+.9,d)); })");
        const char* full = "out vec2 t; void main(){ t=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(t*2.-1.,0,1); }";
        blur = program(full, "in vec2 t; out float o; uniform sampler2D a; uniform vec2 d; uniform vec2 k; void main(){ float s=0.,w=0.; for(int i=-9;i<=9;i++){ float g=exp(-float(i*i)/(2.*k.x*k.x)); s+=g*texture(a,t+d*float(i)).r; w+=g; } o=s/w; }");
        mix = program(full, R"(in vec2 t; out vec4 o; uniform sampler2D a,b,c,e; uniform vec2 size; void main(){ float l=texture(a,t).r, g=texture(b,t).r*1.0+texture(c,t).r*1.15+texture(e,t).r*1.1; float v=l+g; vec3 col=vec3(.03,1.,.33)*min(v,1.15)*.92+vec3(.55,.35,.5)*smoothstep(.75,1.9,l+g*.6); vec2 p=t*2.-1.; col*=1.-.25*dot(p,p)*.5; col*=.94+.06*step(.5,fract(gl_FragCoord.y*.5)); o=vec4(max(col-.055,0.)*1.058,1); })");
        for (GLuint p : { blur, mix }) { glUseProgram(p); const char* n[] = { "a", "b", "c", "e" }; for (int i = 0; i < 4; i++) glUniform1i(glGetUniformLocation(p, n[i]), i); }
        glGenVertexArrays(1, &vao); glBindVertexArray(vao); glGenBuffers(1, &vbo); glBindBuffer(0x8892, vbo); for (int i = 0; i < 2; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, 4, GL_FLOAT, GL_FALSE, sizeof(Line), (void*)(size_t)(i * 16)); glVertexAttribDivisor(i, 1); }
        glGenFramebuffers(7, fbo); glGenFramebuffers(1, &outFbo);
    }
    void target(GLuint& t, GLuint f, int a, int b, GLint kind, GLenum format, GLenum type) { if (!t) glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, kind, a, b, 0, format, type, nullptr); for (GLenum p : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) glTexParameteri(GL_TEXTURE_2D, p, GL_LINEAR); for (GLenum p : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T }) glTexParameteri(GL_TEXTURE_2D, p, 0x812F); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, GL_TEXTURE_2D, t, 0); }
    void size(int a, int b) { if (a == w && b == h) return; w = a; h = b; for (int i = 0; i < 7; i++) { int k = i == 0 ? 1 : i < 3 ? 2 : i < 5 ? 4 : 8; tw[i] = std::max(1, w / k); th[i] = std::max(1, h / k); target(tex[i], fbo[i], tw[i], th[i], 0x822D, GL_RED, GL_FLOAT); } }
    void paint(const std::vector<Line>& v, int a, int b, GLuint to = 0) {
        size(a, b); glBindVertexArray(vao); glBindBuffer(0x8892, vbo); glBufferData(0x8892, v.size() * sizeof(Line), v.data(), 0x88E0); glBindFramebuffer(0x8D40, fbo[0]); glViewport(0, 0, w, h); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND); glBlendEquation(0x8008); glUseProgram(lines); glUniform2f(glGetUniformLocation(lines, "size"), (float)w, (float)h); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)v.size()); glDisable(GL_BLEND); // the brightest line counts, so joints do not shine
        glUseProgram(blur); glActiveTexture(0x84C0); GLint d = glGetUniformLocation(blur, "d"), k = glGetUniformLocation(blur, "k"); float wide = std::min(h / 480.f, 2.2f);
        for (int l = 0; l < 3; l++) { int x = 1 + 2 * l, y = x + 1, from = l ? x - 1 : 0; float s = (l == 0 ? 1.6f : l == 1 ? 2.6f : 4.2f) * wide; glUniform2f(k, std::min(s, 6.f), 0); glViewport(0, 0, tw[x], th[x]); glBindFramebuffer(0x8D40, fbo[x]); glBindTexture(GL_TEXTURE_2D, tex[from]); glUniform2f(d, 1.f / tw[x], 0); glDrawArraysInstanced(GL_TRIANGLES, 0, 3, 1); glBindFramebuffer(0x8D40, fbo[y]); glBindTexture(GL_TEXTURE_2D, tex[x]); glUniform2f(d, 0, 1.f / th[x]); glDrawArraysInstanced(GL_TRIANGLES, 0, 3, 1); }
        glBindFramebuffer(0x8D40, to); glViewport(0, 0, w, h); glUseProgram(mix); const int use[] = { 0, 2, 4, 6 }; for (int i = 0; i < 4; i++) { glActiveTexture(0x84C0 + i); glBindTexture(GL_TEXTURE_2D, tex[use[i]]); } glActiveTexture(0x84C0); glDrawArraysInstanced(GL_TRIANGLES, 0, 3, 1);
    }
    std::vector<unsigned char> picture(const std::vector<Line>& v, int a, int b) { size(a, b); target(outTex, outFbo, a, b, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE); paint(v, a, b, outFbo); if (after) after(); std::vector<unsigned char> p((size_t)a * b * 4); glPixelStorei(GL_PACK_ALIGNMENT, 4); glReadPixels(0, 0, a, b, 0x80E1, GL_UNSIGNED_BYTE, p.data()); return p; } // for saving, from the bottom up
};
