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
        if (argc >= 7 && argc <= 10) {
            // Render an existing 32-bit mono PCM stream. Format is little-endian float.
            std::ifstream src(argv[1], std::ios::binary);
            std::ofstream dst(argv[2], std::ios::binary);
            check(src.good() && dst.good(), "Cannot open input or output");
            s.amp = std::stoi(argv[3]);
            s.on = std::stof(argv[4]); s.off = std::stof(argv[5]);
            if (argc>=8) s.cabinet=std::stoi(argv[7])!=0;
            if (argc>=9) s.gain=std::stof(argv[8]);
            if (argc>=10) s.diMatch=std::stoi(argv[9])!=0;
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
                auto render = [&](int block, float on, float off, bool cab=true) {
                    engine.reset(); s.on=on; s.off=off; s.cabinet=cab;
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
                auto pre = render(37,-60,-60,false);
                check(pre==render(2048,6,-13,false),"Faders or buffer size affect bypass");
                check(*std::max_element(pre.begin(),pre.end())>.0001f && pre!=c,"Bypass routing");
                s.output=-6.0206f;
                auto half=render(128,0,0,false);
                s.output=0.f;
                for (size_t j=0; j<pre.size(); ++j)
                    check(std::abs(half[j]-.5f*pre[j])<.00001f,"Output trim bypassed");
                s.eq[2]=6.f;
                check(pre!=render(128,0,0,false),"EQ disabled by cabinet bypass");
                s.eq[2]=0.f;
                s.diMatch=true;
                auto matched=render(128,0,0);
                check(matched==render(23,0,0),"DI Match depends on block length");
                check((matched!=c)==(s.amp==0),"Match should affect only EVH");
                auto directMatch=render(512,0,0,false);
                check((directMatch!=pre)==(s.amp==0),"Pre-cab Match routing");
                check(directMatch==render(19,-60,-60,false),"DI Match direct output affected by faders");
                if (s.amp==0) {
                    auto left=render(71,0,-60), right=render(63,-60,0);
                    for (size_t j=0; j<matched.size(); ++j)
                        check(std::abs(matched[j]-left[j]-right[j])<.00001f,"Matched mic sum mismatch");
                    s.gain=7.5f;
                    check(matched!=render(67,0,0),"Gain inactive with Match");
                    s.gain=5.f;
                }
                s.diMatch=false;
                for (bool cab : {false,true}) {
                    s.gain=0.f;
                    auto low=render(128,0,0,cab);
                    s.gain=10.f;
                    auto high=render(512,0,0,cab);
                    check(high==render(23,0,0,cab),"Gain depends on block length");
                    s.gain=5.f;
                    const auto& original=cab ? c:pre;
                    check(original==render(131,0,0,cab),"Neutral gain mismatch");
                    check(original!=low && original!=high && low!=high,"Gain is inactive");
                    // A change in level alone must not pass for a change in saturation.
                    double ab=0., aa=0., bb=0.;
                    for (size_t j=0; j<low.size(); ++j) {
                        aa+=low[j]*low[j]; bb+=high[j]*high[j]; ab+=low[j]*high[j];
                    }
                    check(ab*ab < .999999*aa*bb,"Gain is a simple volume control");
                }
                if (rate==44100.) {
                    if (s.amp==0) {
                        auto toggle=[&](bool enabled,int block) {
                            engine.reset(); s.cabinet=true; s.on=s.off=0.f;
                            std::vector<float> out(22000);
                            for (int j=0;j<int(out.size());++j)
                                out[j]=.12f*std::sin(.051f*j)+.04f*std::sin(.318f*j);
                            for (int start : {0,5000,13000}) {
                                s.diMatch=enabled && start==5000;
                                int end=start==0 ? 5000 : start==5000 ? 13000 : int(out.size());
                                for (int j=start;j<end;j+=block) {
                                    auto* ptr=out.data()+j;
                                    engine.process(&ptr,1,std::min(block,end-j),s);
                                }
                            }
                            return out;
                        };
                        auto base=toggle(false,511), changed=toggle(true,511);
                        check(changed==toggle(true,31),"Match transition depends on block length");
                        check(changed!=base && std::equal(base.begin(),base.begin()+5000,changed.begin()),
                              "Match toggle did not respect automation time");
                        check(std::equal(base.begin()+19000,base.end(),changed.begin()+19000),
                              "Match did not settle back to the original signal");
                    }
                    // Switch during a sustained test step. Compare both ends of each ramp
                    // to independent always-on and always-off paths, including their histories.
                    auto stepped=[&](int mode) {
                        engine.reset();
                        std::vector<float> out(22000);
                        std::fill_n(out.begin(),13000,.10f);
                        out[3000]=-.22f;
                        out[3900]=.33f;
                        for (int i=0; i<int(out.size()); i+=100) {
                            s.cabinet=(mode==1 || (mode==2 && (i<3000 || i>=3900)));
                            float* p=out.data()+i;
                            engine.process(&p,1,100,s);
                        }
                        return out;
                    };
                    auto dry=stepped(0), wet=stepped(1), switched=stepped(2);
                    for (int j=0; j<int(dry.size()); ++j) {
                        auto t=std::clamp((j-3000+1)/662.f,0.f,1.f)-std::clamp((j-3900+1)/662.f,0.f,1.f);
                        check(std::abs(switched[j]-(wet[j]+t*(dry[j]-wet[j])))<2.e-5f,"Cab fade or history mismatch");
                    }
                    check(std::abs(dry[12800])<1.e-6f && std::abs(dry.back())<1.e-6f,"Pre-cab DC leak");
                }
            }
            std::cout << "Passed at " << int(rate) << " Hz, PDC " << delay << "\n";
        }
    } catch (std::exception& e) {std::cerr << e.what() << "\n"; return 1;}
}
