#include "Engine.h"
#include "Profiles.h"
#include "DiMatch.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#if defined(__SSE2__) || defined(_M_X64)
 #include <emmintrin.h>
#endif

namespace rot {
namespace {
constexpr int stages = 3, preTaps = 512, micTaps = 2048;
constexpr double internalRate = 44100.0, pi = 3.14159265358979323846;
struct Model { const float *drive, *on, *off; float directGain; };
// Fixed trims match pre-cab AC RMS to the unity mic mix over 15-56 s of each DI pair.
constexpr Model models[] = {
    {profile::drive0, profile::on0, profile::off0, .09778f},
    {profile::drive1, profile::on1, profile::off1, .09040f},
    {profile::drive2, profile::on2, nullptr, .04984f}
};
constexpr int cabFadeSamples = 662; // 15 ms at the fixed 44.1 kHz processing rate
constexpr double dcStep = 1.0 - 0.9978651441935537; // 1 - exp(-2*pi*15/44100)
static_assert(std::size(profile::drive0) == preTaps * stages + 6);
static_assert(std::size(profile::on0) == micTaps);
static_assert(std::size(profile::blackstarDi5150) == preTaps);
float dbGain(float db) noexcept { return db <= -60 ? 0.f : std::pow(10.f, db / 20.f); }

// The session identifies one drive setting. Move the three operating points
// independently of the input trim. Most of the range is in the middle stage.
struct Drive {
    float stage[stages] {1,1,1};
    float trim[3] {1,1,1};
};
Drive driveAt(float t) noexcept {
    if (t == 0.f) return {}; // exact unity at 5.0
    Drive d;
    constexpr float below[] {8.f,16.f,12.f}, above[] {3.f,9.f,4.f};
    for (int i=0; i<stages; ++i)
        d.stage[i]=dbGain(t*(t<0 ? below[i] : above[i]));
    // Fixed partial compensation, based on RMS changes on the reference DIs.
    // No envelope follower, so the player's dynamics still get through.
    constexpr float lift[] {10.f,4.f,4.5f}, cut[] {2.35f,1.1f,2.3f};
    for (int i=0; i<3; ++i)
        d.trim[i]=dbGain(t<0 ? lift[i]*t*t-t : -cut[i]*t);
    return d;
}

// The duplicated history makes every dot product contiguous, even on wrap.
// Direct convolution has no block-size restrictions or added block delay.
template<int N> struct History {
    int at = 0;
    alignas(16) std::array<float, 2 * N> data {};
    void push(float v) noexcept {
        at = (at + N - 1) & (N - 1);
        data[at] = data[at + N] = v;
    }
    float dot(const float* h) const noexcept {
        const auto* x = data.data() + at;
       #if defined(__SSE2__) || defined(_M_X64)
        auto a = _mm_setzero_ps(), b = a, c = a, d = a;
        for (int j = 0; j < N; j += 16) {
            a = _mm_add_ps(a, _mm_mul_ps(_mm_loadu_ps(x+j),    _mm_loadu_ps(h+j)));
            b = _mm_add_ps(b, _mm_mul_ps(_mm_loadu_ps(x+j+4),  _mm_loadu_ps(h+j+4)));
            c = _mm_add_ps(c, _mm_mul_ps(_mm_loadu_ps(x+j+8),  _mm_loadu_ps(h+j+8)));
            d = _mm_add_ps(d, _mm_mul_ps(_mm_loadu_ps(x+j+12), _mm_loadu_ps(h+j+12)));
        }
        auto sum = _mm_add_ps(_mm_add_ps(a, b), _mm_add_ps(c, d));
        sum = _mm_add_ps(sum, _mm_movehl_ps(sum, sum));
        return _mm_cvtss_f32(_mm_add_ss(sum, _mm_shuffle_ps(sum,sum,0x55)));
       #else
        float s = 0.f;
        for (int j = 0; j < N; ++j) s += x[j]*h[j];
        return s;
       #endif
    }
};

struct Path {
    History<preTaps> pre[stages];
    History<micTaps> mic;
    double dc = 0;
    float distort(float x, const Model& model, const float* offset, const Drive& drive,
                  int modelIndex, float match) noexcept {
        x *= 10.f;
        const auto* coeff = model.drive;
        const auto* bias = coeff + stages * preTaps;
        for (int i = 0; i < stages; ++i) {
            pre[i].push(x);
            // Both first-stage filters share the same live DI history. Evaluate
            // the extra dot product only during a change of input profile.
            const float* taps = coeff + i*preTaps;
            const bool alternate = i == 0 && match > 0.f;
            float filtered = pre[i].dot(alternate ? profile::blackstarDi5150 : taps);
            if (alternate && match < 1.f) {
                const float original = pre[i].dot(taps);
                filtered = original + match * (filtered - original);
            }
            const float u = filtered * drive.stage[i];
            x = std::tanh(u + bias[i]) - offset[i] + bias[stages+i] * u;
        }
        return x * drive.trim[modelIndex];
    }
    float listen(float x, const Model& model, float on, float off, float cabMix) noexcept {
        // Keep both histories warm. The original FIR suppresses the DC from the
        // asymmetric stages. Provide separate DC rejection on the direct path.
        const double ac = double(x) - dc;
        dc += dcStep * ac;
        const float direct = float(ac) * model.directGain;
        mic.push(x);
        if (cabMix <= 0.f) return direct;
        float y = on > 0 ? mic.dot(model.on) * on : 0;
        if (model.off != nullptr && off > 0) y += mic.dot(model.off) * off;
        if (cabMix >= 1.f) return y;
        return direct + cabMix * (y - direct);
    }
};

struct Ramp {
    float value = 0, goal = 0, delta = 0;
    int left = 0;
    void set(float v, int n) noexcept {
        if (n == 0) { goal = value = v; left = 0; }
        else if (v != goal) { goal = v; left = n; delta = (v - value) / n; }
    }
    float next() noexcept {
        if (left > 0) value = (--left == 0) ? goal : value + delta;
        return value;
    }
};

// Fixed-rate processing keeps both drive dynamics and mic timing at capture rate.
// A symmetric, Blackman-windowed sinc bank covers fractional input timestamps.
struct Delay {
    static constexpr int size = 1024;
    std::array<float, size> values {};
    float& operator[](int64_t n) noexcept { return values[static_cast<size_t>(n) & (size-1)]; }
};
struct Sinc {
    static constexpr int phases = 1024;
    int half = 0;
    std::vector<float> bank;
    void init(double ratio) {
        half = std::min(480, int(std::ceil(16.0 * std::max(1.0, ratio))));
        bank.resize((phases+1) * 2 * half);
        const double cut = .955 / std::max(1.0, ratio);
        for (int p = 0; p <= phases; ++p) {
            auto* weights = bank.data() + p * 2 * half;
            double sum = 0;
            for (int j = 0; j < 2*half; ++j) {
                double d = j - half + 1 - double(p) / phases;
                double a = pi * d / half;
                double w = .42 + .5*std::cos(a) + .08*std::cos(2*a);
                double s = std::abs(d) < 1.e-10 ? cut : std::sin(pi*cut*d)/(pi*d);
                weights[j] = float(w*s);
                sum += w*s;
            }
            for (int j=0; j<2*half; ++j) weights[j] /= float(sum);
        }
    }
    float get(Delay& delay, double t) const noexcept {
        auto k = int64_t(std::floor(t));
        const int phase = int((t - double(k)) * phases + .5);
        const auto* weights = bank.data() + phase * 2*half;
        float sum = 0.f;
        for (int j=0; j<2*half; ++j) sum += weights[j] * delay[k-half+1+j];
        return sum;
    }
};

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0;
    void design(double rate, double freq, double q, int kind, float db) noexcept {
        if (std::abs(db) < 1.e-5) { *this = {}; return; }
        const double a = std::pow(10.,db/40.), w = 2*pi*std::min(freq,rate*.44)/rate;
        const double c = std::cos(w), alpha = std::sin(w)/(2*q);
        if (kind == 0) {
            const double n = 1/(1+alpha/a);
            b0 = (1+alpha*a)*n; b1 = a1 = -2*c*n;
            b2 = (1-alpha*a)*n; a2 = (1-alpha/a)*n;
        } else {
            const double s = 2*std::sqrt(a)*alpha, plus = a+1, minus = a-1;
            const double n = 1/(plus-kind*minus*c+s);
            b0 = a*(plus+kind*minus*c+s)*n;
            b1 = -2*a*(kind*minus+plus*c)*n;
            b2 = a*(plus+kind*minus*c-s)*n;
            a1 = 2*(kind*minus-plus*c)*n;
            a2 = (plus-kind*minus*c-s)*n;
        }
    }
};
struct Memory {
    double x1=0,x2=0,y1=0,y2=0;
    float tick(float x,const Biquad& k) noexcept {
        double y=k.b0*x+k.b1*x1+k.b2*x2-k.a1*y1-k.a2*y2;
        x2=x1; x1=x; y2=y1; y1=y;
        return float(y);
    }
};
// Small residual corrections after clipping, calibrated against 5150 ON+OFF.
// The same correction feeds both microphones and the pre-cabinet output.
struct MatchBand { double hz, q; float db; };
constexpr MatchBand matchBands[] {
    {115,4,1.15f}, {139,5,-1.65f}, {165,4,.45f}, {285,3,-.4f}, {535,1.25,-.49f}
};
struct Channel {
    Path path[3];
    Memory filter[5];
    std::array<Memory,std::size(matchBands)> matchFilter {};
    Delay input,output;
};
} // namespace

struct Engine::Impl {
    Channel ch[2];
    Sinc inputSinc, outputSinc;
    double rate = internalRate, ratio = 1;
    int delay = 0, control = 0;
    int64_t hostIndex = 0, internalIndex = 0;
    Ramp input, output, on, off, cabinet, mix[3], tone[5], gainPosition, diMatch;
    std::array<Drive, 101> driveTable;
    Biquad eq[5];
    Biquad matchEq[std::size(matchBands)];
    float offsets[3][3] {};
    bool first = true;
    void clear() noexcept {
        for (auto& c: ch) c = {};
        hostIndex = internalIndex = control = 0;
        first = true;
    }
    void configure(const Settings& s) noexcept {
        int n = first ? 0 : int(rate*.016);
        input.set(dbGain(s.input), n); output.set(dbGain(s.output), n);
        on.set(dbGain(s.on),n); off.set(dbGain(s.off),n);
        cabinet.set(s.cabinet ? 1.f : 0.f, first ? 0 : cabFadeSamples);
        if (s.diMatch && diMatch.value == 0.f)
            for (auto& c: ch) c.matchFilter = {};
        diMatch.set(s.diMatch ? 1.f : 0.f, first ? 0 : 882);
        const float knob = std::isfinite(s.gain) ? std::clamp(s.gain,0.f,10.f) : 5.f;
        gainPosition.set(knob*10.f, first ? 0 : 882); // 20 ms at internalRate
        for (int i=0; i<5; ++i) tone[i].set(s.eq[size_t(i)],first ? 0 : std::max(1,n/16));
        for (int i=0; i<3; ++i) {
            if (i == s.amp && mix[i].value == 0 && !first) {
                for (auto& c: ch) {
                    c.path[i] = {};
                    if (i == 0) c.matchFilter = {};
                }
            }
            mix[i].set(i == s.amp ? 1.f : 0.f, first ? 0 : 1323);
        }
        first = false;
    }
    void updateTone() noexcept {
        bool update = (hostIndex == 0);
        for (auto& r : tone) update |= r.left > 0;
        if (!update) return;
        eq[0].design(rate, 180, .7071, -1, tone[0].next());
        eq[1].design(rate, 720, .83, 0, tone[1].next());
        eq[2].design(rate, 2350, .7071, 1, tone[2].next());
        eq[3].design(rate, 4600, .78, 1, tone[3].next());
        eq[4].design(rate, 105, 1.18, 0, tone[4].next());
    }
    Drive nextDrive() noexcept {
        const float pos=std::clamp(gainPosition.next(),0.f,100.f);
        const size_t idx=size_t(pos);
        const float f=pos-float(idx);
        const auto& a=driveTable[idx];
        if (f==0.f || idx+1==driveTable.size()) return a;
        const auto& b=driveTable[idx+1];
        Drive out;
        for (int i=0; i<stages; ++i) out.stage[i]=a.stage[i]+f*(b.stage[i]-a.stage[i]);
        for (int i=0; i<3; ++i) out.trim[i]=a.trim[i]+f*(b.trim[i]-a.trim[i]);
        return out;
    }
    void compute(float* frame,int channels) noexcept {
        const auto drive=nextDrive();
        const float cabMix = cabinet.next();
        const float blend = diMatch.next();
        float amount[3];
        for (int i=0; i<3; ++i) amount[i] = mix[i].next();
        for (int c=0; c<channels; ++c) {
            float sum = 0;
            for (int i=0; i<3; ++i) {
                if (amount[i] <= 0) continue;
                auto& path = ch[c].path[i];
                const float match = i == 0 ? blend : 0.f;
                float x = path.distort(frame[c],models[i],offsets[i],drive,i,match);
                if (match > 0.f) {
                    float corrected = x;
                    for (size_t j=0; j<std::size(matchBands); ++j)
                        corrected = ch[c].matchFilter[j].tick(corrected,matchEq[j]);
                    x = match >= 1.f ? corrected : x + match * (corrected - x);
                }
                sum += amount[i] * path.listen(x,models[i],on.value,off.value,cabMix);
            }
            frame[c] = sum;
        }
    }
    Peaks process(float* const* audio, int channels, int count, const Settings& s) noexcept {
        if (count < 1 || channels < 1 || channels > 2) return {};
        configure(s);
        Peaks peaks;
        for (int i = 0; i < count; ++i, ++hostIndex) {
            float frame[2] {};
            float gain = input.next(), out = output.next();
            on.next(); off.next();
            if ((control++ & 15) == 0) { control = 1; updateTone(); }
            for (int c = 0; c < channels; ++c) {
                const float v = audio[c][i];
                frame[c] = std::isfinite(v) ? std::clamp(v * gain, -8.f, 8.f) : 0.f;
                peaks.input = std::max(peaks.input,std::abs(frame[c]));
            }
            if (delay == 0) {
                compute(frame,channels);
            } else {
                for (int c=0; c<channels; ++c) ch[c].input[hostIndex] = frame[c];
                while (double(internalIndex)*ratio <= double(hostIndex)+1.e-8) {
                    const double time = double(internalIndex)*ratio - inputSinc.half;
                    for (int c=0; c<channels; ++c)
                        frame[c] = inputSinc.get(ch[c].input,time);
                    compute(frame,channels);
                    for (int c=0; c<channels; ++c) ch[c].output[internalIndex] = frame[c];
                    ++internalIndex;
                }
                const double time = double(hostIndex-delay+inputSinc.half)/ratio;
                for (int c=0; c<channels; ++c)
                    frame[c] = outputSinc.get(ch[c].output,time);
            }
            for (int c=0; c<channels; ++c) {
                float v = frame[c];
                for (int j=0; j<5; ++j) v = ch[c].filter[j].tick(v,eq[j]);
                v *= out;
                peaks.output = std::max(peaks.output,std::abs(v));
                audio[c][i] = v;
            }
        }
        return peaks;
    }
};

Engine::Engine() : impl(std::make_unique<Impl>()) {}
Engine::~Engine() = default;
int Engine::prepare(double rate) {
    auto& e = *impl;
    e.rate = (std::isfinite(rate) && rate >= 8000 && rate <= 768000) ? rate : internalRate;
    e.ratio = e.rate / internalRate;
    e.delay = 0;
    if (e.ratio != 1.) {
        e.inputSinc.init(e.ratio);
        e.outputSinc.init(1./e.ratio);
        e.delay = int(std::ceil(e.inputSinc.half + e.outputSinc.half*e.ratio));
    }
    for (size_t i=0; i<e.driveTable.size(); ++i)
        e.driveTable[i]=driveAt((float(i)-50.f)/50.f);
    for (size_t j=0; j<std::size(matchBands); ++j) {
        const auto& band = matchBands[j];
        e.matchEq[j].design(internalRate,band.hz,band.q,0,band.db);
    }
    for (int i=0; i<3; ++i)
        for (int j=0; j<3; ++j)
            e.offsets[i][j] = std::tanh(models[i].drive[stages*preTaps+j]);
    e.clear();
    return e.delay;
}
void Engine::reset() noexcept { impl->clear(); }
Peaks Engine::process(float* const* audio, int channels, int count, const Settings& settings) noexcept {
    return impl->process(audio, channels, count, settings);
}
}
