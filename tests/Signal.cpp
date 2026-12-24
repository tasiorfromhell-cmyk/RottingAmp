#include "Engine.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <string>

static void check(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    try {
        rot::Engine engine;
        rot::Settings s;
        if (argc == 7) {
            // Render an existing 32-bit mono PCM stream. Format is little-endian float.
            std::ifstream src(argv[1], std::ios::binary);
            std::ofstream dst(argv[2], std::ios::binary);
            check(src.good() && dst.good(), "Cannot open input or output");
            s.amp = std::stoi(argv[3]);
            s.on = std::stof(argv[4]); s.off = std::stof(argv[5]);
            auto rate = std::stod(argv[6]);
            auto latency = engine.prepare(rate);
            auto t = std::chrono::steady_clock::now();
            long count = 0;
            float peak = 0;
            for (;;) {
                float samples[317];
                auto* ptr = samples;
                src.read(reinterpret_cast<char*>(samples), sizeof(samples));
                auto n = int(src.gcount()/sizeof(float));
                if (!n) break;
                auto p = engine.process(&ptr,1,n,s);
                peak = std::max(peak,p.output);
                dst.write(reinterpret_cast<char*>(samples), n*sizeof(float));
                count += n;
            }
            double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
            std::cout << "PDC " << latency << " peak " << peak << " realtime x" << count/rate/seconds << "\n";
            return 0;
        }
        for (auto rate : { 32000., 44100., 48000., 88200., 96000., 192000. }) {
            int delay = engine.prepare(rate);
            check(rate == 44100 ? delay == 0 : delay > 0,"Bad latency");
            for (s.amp=0; s.amp<3; ++s.amp) {
                auto render = [&](int block, float on, float off) {
                    engine.reset(); s.on=on; s.off=off;
                    std::vector<float> out(17003,0), right(out);
                    out[49]=.33f;
                    for (int i=0; i<int(out.size()); i+=block) {
                        float* data[] = {out.data()+i,right.data()+i};
                        engine.process(data,2,std::min(block,int(out.size())-i),s);
                    }
                    for (auto r : right) check(std::abs(r)<1.e-7f,"Stereo crosstalk");
                    for (auto l : out) check(std::isfinite(l),"Non-finite output");
                    return out;
                };
                auto a=render(17,0,-60), b=render(257,-60,0);
                auto c=render(512,0,0), d=render(1,0,0);
                check(c==d,"Block size changed output");
                check(*std::max_element(a.begin(),a.end())>.0001f,"Silent ON");
                check((*std::max_element(b.begin(),b.end())>.0001f)==(s.amp!=2),"Incorrect OFF routing");
                for (size_t j=0; j<a.size(); ++j)
                    check(std::abs(c[j]-a[j]-b[j])<.00001f,"Mic sum mismatch");
            }
            std::cout << "Passed at " << int(rate) << " Hz, PDC " << delay << "\n";
        }
    } catch (std::exception& e) {std::cerr << e.what() << "\n"; return 1;}
}
