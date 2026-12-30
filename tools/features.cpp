// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
// What the app's own ear (lips.h) hears in raw sound: features in.f32 out.f32     in: 48000 Hz mono float.   out: for every 10 ms the inputs of the network, then loudness in dB
#include <fstream>
#include <iterator>
#include <vector>
#include "../lips.h"
int main(int n, char** a) {
    for (int i = 1; i + 1 < n; i += 2) {
        std::ifstream in(a[i], std::ios::binary | std::ios::ate); std::vector<float> x((size_t)in.tellg() / 4), y; in.seekg(0); in.read((char*)x.data(), x.size() * 4);
        Ear ear; Down down; float s, row[INPUTS + 1]; for (float v : x) if (down.put(v, s) && ear.hear(s)) { ear.inputs(row); row[INPUTS] = ear.quiet ? -100 : ear.db; y.insert(y.end(), row, row + INPUTS + 1); }
        std::ofstream(a[i + 1], std::ios::binary).write((char*)y.data(), y.size() * 4);
    }
}
