#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <map>
#include "BinaryData.h"
using namespace juce;

// One row per parameter: drives both the host parameter and its on-screen control.
// type: k knob, t toggle, c choice. x,y = centre in the 2576x1104 design.
struct Spec { const char *id,*name; char type; int x,y,size; float lo,hi,def; const char* items; };
static const Spec specs[] = {
 {"console","Console",'c',1453,131,160,0,2,0,"Neve,SSL,API"},{"condrive","Drive",'k',1617,104,56,0,1,.2f},
 {"noise","Circuit noise",'t',1776,101,170,0,1,0},{"hiss","Tape hiss",'t',1757,137,135,0,1,0},
 {"os","Oversampling",'t',1975,135,170,0,1,0},{"bypass","Bypass",'t',2121,113,100,0,1,0},
 {"ingain","Input",'k',2330,116,70,-24,24,0},{"phase","Invert",'t',2423,113,60,0,1,0},{"hpf","HPF",'k',2505,116,70,20,400,80},
 {"on1","On",'t',310,273,60,0,1,1},{"on2","On",'t',654,273,60,0,1,1},{"on3","On",'t',998,273,60,0,1,1},{"on4","On",'t',1342,273,60,0,1,1},
 {"on5","On",'t',1686,273,60,0,1,1},{"on6","On",'t',2030,273,60,0,1,0},{"on7","On",'t',2507,273,60,0,1,0},
 {"defreq","Frequency",'k',116,393,104,2000,12000,6000},{"dethr","Threshold",'k',265,393,104,-48,0,-24},{"dered","Reduction",'k',116,573,104,0,10,4},
 {"listen","Listen",'t',116,709,90,0,1,0},{"gthr","Gate thresh",'k',116,812,80,-90,-20,-70},{"grel","Gate release",'k',265,812,80,20,500,120},
 {"body","Body 200 Hz",'k',432,655,76,-12,12,2},{"pres","Presence 2.5k",'k',533,655,76,-12,12,2},{"air","Air 12k",'k',634,655,76,-12,12,3},
 {"tilt","Tone tilt",'k',533,818,80,-6,6,0},{"eqpost","EQ post-comp",'t',904,201,110,0,1,0},
 {"cthr","Threshold",'k',803,540,104,-48,0,-18},{"ratio","Ratio",'k',951,540,104,1,20,3},{"att","Attack ms",'k',779,699,70,.1f,100,12},
 {"rel","Release ms",'k',877,699,70,10,1000,120},{"makeup","Makeup dB",'k',975,699,70,0,18,3},
 {"cmode","Mode",'c',818,835,170,0,2,0,"VCA,OPTO,FET"},{"cmix","Dry / wet",'k',970,826,70,0,1,.75f},
 {"smode","Mode",'c',1221,362,260,0,2,1,"Tube,Tape,Transformer"},{"drive","Drive",'k',1145,482,104,0,100,25},
 {"speed","Tape speed IPS",'c',1298,475,100,0,2,1,"7.5,15,30"},{"sat","Saturation",'k',1145,657,80,0,1,.2f},{"bias","Tape bias",'k',1298,657,80,-1,1,0},
 {"wow","Wow & flutter",'k',1145,812,76,0,1,0},{"warm","Warmth",'k',1298,812,76,0,1,.3f},
 {"exc","Exciter / air",'k',1490,394,104,0,1,.2f},{"clar","Clarity",'k',1639,394,104,-6,6,0},{"width","Width / doubler",'k',1565,590,104,0,1,.2f},
 {"formant","Formant",'k',1490,782,100,-6,6,0},{"pres2","Presence",'k',1639,782,100,-6,6,0},
 {"key","Key",'c',1855,350,110,0,11,0,"C,C#,D,Eb,E,F,F#,G,Ab,A,Bb,B"},{"scale","Scale",'c',1975,350,110,0,1,0,"Major,Minor"},
 {"lint","Left note",'c',1802,556,90,0,6,2,"-Oct,-5th,-3rd,Unison,+3rd,+5th,+Oct"},{"cint","Center note",'c',1909,556,90,0,6,6,"-Oct,-5th,-3rd,Unison,+3rd,+5th,+Oct"},
 {"rint","Right note",'c',2016,556,90,0,6,5,"-Oct,-5th,-3rd,Unison,+3rd,+5th,+Oct"},
 {"llev","Level",'k',1802,618,66,0,1,.6f},{"clev","Level",'k',1909,618,66,0,1,.4f},{"rlev","Level",'k',2016,618,66,0,1,.6f},
 {"lpan","Pan",'k',1802,715,56,-1,1,-.7f},{"cpan","Pan",'k',1909,715,56,-1,1,0},{"rpan","Pan",'k',2016,715,56,-1,1,.7f},
 {"human","Humanize",'k',1839,821,80,0,1,.3f},{"hmix","Harmony mix",'k',1980,821,80,0,1,.3f},
 {"v1det","Detune",'k',2136,593,42,-30,30,-9},{"v2det","Detune",'k',2286,593,42,-30,30,0},{"v3det","Detune",'k',2436,593,42,-30,30,9},
 {"v1del","Delay",'k',2136,646,42,1,40,12},{"v2del","Delay",'k',2286,646,42,1,40,18},{"v3del","Delay",'k',2436,646,42,1,40,24},
 {"v1pan","Pan",'k',2136,706,46,-1,1,-.6f},{"v2pan","Pan",'k',2286,706,46,-1,1,0},{"v3pan","Pan",'k',2436,706,46,-1,1,.6f},
 {"v1lev","Level",'k',2201,706,46,0,1,.7f},{"v2lev","Level",'k',2351,706,46,0,1,.7f},{"v3lev","Level",'k',2501,706,46,0,1,.7f},
 {"rate","Rate Hz",'k',2161,834,58,.05f,5,.6f},{"depth","Depth",'k',2262,834,58,0,1,.5f},{"fb","Feedback",'k',2364,834,58,0,.8f,.2f},{"chmix","Chorus mix",'k',2472,834,58,0,1,.3f},
 {"limon","Brickwall limiter",'t',1643,965,200,0,1,1},{"ceil","Ceiling dB",'k',1590,1025,62,-12,0,-.2f},{"lrel","Release ms",'k',1704,1025,62,10,500,80},
 {"outgain","Gain dB",'k',1894,1023,70,-18,18,0},{"mix","Mix",'k',2297,1023,70,0,1,1}};

struct Ring {
  std::vector<float> b = std::vector<float>(65536, 0.f); int w = 0;
  void push(float x) { b[(size_t)(w = (w + 1) & 65535)] = x; }
  float read(float d) const { float p = (float)w - d + 65536.f; int i = (int)p; float f = p - (float)i;
    return b[(size_t)(i & 65535)] * (1 - f) + b[(size_t)((i + 1) & 65535)] * f; }
};
struct Shifter { // two crossfaded delay taps
  Ring r; float ph = 0;
  float tick(float x, float ratio) { r.push(x); if (std::abs(ratio - 1) < 1e-4f) return x;
    ph += (1 - ratio) / 2048.f; ph -= std::floor(ph); float q = ph < .5f ? ph + .5f : ph - .5f;
    return r.read(ph * 2048 + 2) * std::sin(MathConstants<float>::pi * ph) * std::sin(MathConstants<float>::pi * ph)
         + r.read(q * 2048 + 2) * std::sin(MathConstants<float>::pi * q) * std::sin(MathConstants<float>::pi * q); }
};

class Vox : public AudioProcessor, private AsyncUpdater {
public:
  UndoManager undo;
  AudioProcessorValueTreeState state { *this, &undo, "VOX", layout() };
  std::atomic<float> inPk{0}, outPk{0}, gr{0}, dsGr{0}, scope[2048]; std::atomic<int> note{-1}; int sp = 0;
  ValueTree other; AudioProcessLoadMeasurer load;

  static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& s : specs) {
      ParameterID id { s.id, 1 };
      if (s.type == 't') l.add(std::make_unique<AudioParameterBool>(id, s.name, s.def > .5f));
      else if (s.type == 'c') l.add(std::make_unique<AudioParameterChoice>(id, s.name, StringArray::fromTokens(s.items, ",", ""), (int)s.def));
      else { NormalisableRange<float> r(s.lo, s.hi); if (s.lo > 0 && s.hi / s.lo >= 10) r.setSkewForCentre(std::sqrt(s.lo * s.hi));
             l.add(std::make_unique<AudioParameterFloat>(id, String(s.id) + " " + s.name, r, s.def)); }
    }
    return l;
  }
  std::map<std::string, std::atomic<float>*> raw;
  float P(const char* id) const { return raw.at(id)->load(); }
  Vox() : AudioProcessor(BusesProperties().withInput("In", AudioChannelSet::stereo()).withOutput("Out", AudioChannelSet::stereo())) {
    for (auto& s : specs) raw[s.id] = state.getRawParameterValue(s.id);
    for (auto& x : scope) x = 0;
    other = state.copyState();
  }

  using Filt = dsp::ProcessorDuplicator<dsp::IIR::Filter<float>, dsp::IIR::Coefficients<float>>;
  Filt f[11];
  dsp::StateVariableTPTFilter<float> hp, ess, exhp;
  dsp::Oversampling<float> os { 2, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
  dsp::DryWetMixer<float> mixer { 64 };
  Ring wowR[2], dbl, chR[3]; Shifter harm[3], det[3]; Random rnd;
  float sr = 44100, essEnv = 0, gEnv = 0, gGain = 1, cEnv = 0, lim = 1, wph = 0, cph = 0, hum[3] {}, semi[3] {}, dcx[2] {}, dcy[2] {}, hz = 0;
  float det_[512] {}; int dn = 0, dc = 0; float dsum = 0;

  void filters() {
    using C = dsp::IIR::ArrayCoefficients<float>;
    auto G = [](float db) { return Decibels::decibelsToGain(db); };
    *f[0].state = C::makePeakFilter(sr, 200, .8f, G(P("body")));
    *f[1].state = C::makePeakFilter(sr, 2500, .9f, G(P("pres")));
    *f[2].state = C::makeHighShelf(sr, 12000, .7f, G(P("air")));
    *f[3].state = C::makeLowShelf(sr, 800, .5f, G(-P("tilt")));
    *f[4].state = C::makeHighShelf(sr, 800, .5f, G(P("tilt")));
    *f[5].state = C::makeHighShelf(sr, 6000, .7f, G(-6 * P("warm")));
    const float top[] { 11000, 16000, 20000 };
    *f[6].state = C::makeLowPass(sr, jmin(top[(int)P("speed")], sr * .45f));
    *f[7].state = C::makePeakFilter(sr, 4000, .7f, G(P("clar")));
    *f[8].state = C::makePeakFilter(sr, 5500, 1.f, G(P("pres2")));
    // formant: moves two vocal resonances (an approximation, not true formant shifting)
    float k = std::pow(2.f, P("formant") / 12.f), a = std::abs(P("formant"));
    *f[9].state = C::makePeakFilter(sr, 700 * k, 2.f, G(a));
    *f[10].state = C::makePeakFilter(sr, 1800 * k, 2.f, G(a * .7f));
  }
  void prepareToPlay(double rate, int n) override {
    sr = (float)rate; load.reset(rate, n); dsp::ProcessSpec s { rate, (uint32)n, 2 };
    filters(); for (auto& x : f) x.prepare(s);
    hp.prepare(s); hp.setType(dsp::StateVariableTPTFilterType::highpass);
    ess.prepare(s); ess.setType(dsp::StateVariableTPTFilterType::bandpass);
    exhp.prepare(s); exhp.setType(dsp::StateVariableTPTFilterType::highpass); exhp.setCutoffFrequency(5000);
    os.initProcessing((size_t)n); mixer.prepare(s); mixer.setMixingRule(dsp::DryWetMixingRule::linear);
    handleAsyncUpdate();
  }
  void handleAsyncUpdate() override { setLatencySamples(P("os") > .5f ? roundToInt(os.getLatencyInSamples()) : 0); }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override {
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() && l.getMainInputChannels() > 0 && l.getMainInputChannels() <= 2; }
  AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }

  float coef(float ms) const { return std::exp(-1.f / (ms * .001f * sr)); }
  void run(int i, dsp::AudioBlock<float>& b) { dsp::ProcessContextReplacing<float> c(b); f[i].process(c); }

  void detect(float x) { // autocorrelation pitch tracker on a 4x-decimated signal
    dsum += x; if (++dc < 4) return; det_[dn++] = dsum * .25f; dc = 0; dsum = 0; if (dn < 512) return; dn = 0;
    float fs = sr / 4, v[200] {}, best = 0; int lo = jmax(2, (int)(fs / 800)), hi = jmin(198, (int)(fs / 80));
    for (int l = lo - 1; l <= hi + 1; ++l) { float a = 0, m = 1e-9f;
      for (int i = 0; i + l < 512; ++i) { a += det_[i] * det_[i + l]; m += det_[i] * det_[i] + det_[i + l] * det_[i + l]; }
      v[l] = 2 * a / m; if (l >= lo && l <= hi) best = jmax(best, v[l]); }
    if (best < .7f) return;
    for (int l = lo; l <= hi; ++l) if (v[l] > .9f * best && v[l] >= v[l - 1] && v[l] >= v[l + 1]) {
      float d = v[l - 1] - 2 * v[l] + v[l + 1], off = d != 0 ? .5f * (v[l - 1] - v[l + 1]) / d : 0;
      hz = fs / ((float)l + off); note = roundToInt(69 + 12 * std::log2(hz / 440)); return; }
  }
  float diatonic(int steps) const { // semitones for a scale-degree interval in the chosen key
    const int sc[2][7] { {0,2,4,5,7,9,11}, {0,2,3,5,7,8,10} }; auto& s = sc[(int)P("scale")];
    int pc = (jmax(0, note.load()) - (int)P("key") + 120) % 12, idx = 0;
    for (int i = 1; i < 7; ++i) if (std::abs(s[i] - pc) < std::abs(s[idx] - pc)) idx = i;
    int t = idx + steps + 14; return (float)(s[t % 7] + 12 * (t / 7 - 2) - s[idx]); }

  void processBlock(AudioBuffer<float>& buf, MidiBuffer&) override {
    ScopedNoDenormals nd; int n = buf.getNumSamples(); AudioProcessLoadMeasurer::ScopedTimer timer(load, n); dsGr = 0;
    if (getTotalNumInputChannels() == 1) buf.copyFrom(1, 0, buf, 0, 0, n);
    float* d[2] { buf.getWritePointer(0), buf.getWritePointer(1) };
    dsp::AudioBlock<float> block(buf);
    bool ovs = P("os") > .5f, byp = P("bypass") > .5f;
    int lat = ovs ? roundToInt(os.getLatencyInSamples()) : 0;
    if (lat != getLatencySamples()) triggerAsyncUpdate();
    mixer.setWetLatency((float)lat); mixer.setWetMixProportion(byp ? 0.f : P("mix")); mixer.pushDrySamples(block);
    filters(); inPk = buf.getMagnitude(0, n);

    // input, console, de-esser, gate
    float ig = Decibels::decibelsToGain(P("ingain")) * (P("phase") > .5f ? -1.f : 1.f);
    hp.setCutoffFrequency(P("hpf")); ess.setCutoffFrequency(jmin(P("defreq"), sr * .45f));
    const float cb[] { .15f, .02f, .08f }; float bias = cb[(int)P("console")], cg = 1 + 3 * P("condrive");
    float noise = (P("noise") > .5f ? .0002f : 0) + (P("hiss") > .5f ? .0005f : 0);
    for (int i = 0; i < n; ++i) {
      float x[2], band[2];
      for (int c = 0; c < 2; ++c) { x[c] = hp.processSample(c, d[c][i] * ig);
        if (P("condrive") > 0) x[c] = (std::tanh(cg * x[c] + bias) - std::tanh(bias)) / cg;
        x[c] += noise * (rnd.nextFloat() * 2 - 1); band[c] = ess.processSample(c, x[c]); }
      if (P("on1") > .5f) {
        essEnv = jmax(std::abs(band[0] + band[1]) * .5f, essEnv * coef(40));
        float red = jlimit(0.f, P("dered"), Decibels::gainToDecibels(essEnv) - P("dethr")), k = 1 - Decibels::decibelsToGain(-red); dsGr = jmax(dsGr.load(), red);
        gEnv = jmax(std::abs(x[0] + x[1]) * .5f, gEnv * coef(30));
        float tgt = Decibels::gainToDecibels(gEnv) > P("gthr") ? 1.f : 0.f, a = coef(tgt > gGain ? 2 : P("grel"));
        gGain = tgt + a * (gGain - tgt);
        for (int c = 0; c < 2; ++c) x[c] = P("listen") > .5f ? band[c] : (x[c] - k * band[c]) * gGain;
      }
      for (int c = 0; c < 2; ++c) d[c][i] = x[c];
      detect((x[0] + x[1]) * .5f);
    }

    bool eq = P("on2") > .5f, post = P("eqpost") > .5f;
    auto doEq = [&] { for (int i = 0; i < 5; ++i) run(i, block); };
    if (eq && !post) doEq();
    if (P("on3") > .5f) {
      int m = (int)P("cmode"); float aa = coef(P("att") * (m == 2 ? .3f : 1)), ar = coef(P("rel") * (m == 1 ? 3 : 1));
      float knee = m == 1 ? 10.f : 2.f, slope = 1 - 1 / P("ratio"), mk = Decibels::decibelsToGain(P("makeup")), wet = P("cmix"), maxGr = 0;
      for (int i = 0; i < n; ++i) {
        float lv = Decibels::gainToDecibels(jmax(std::abs(d[0][i]), std::abs(d[1][i])));
        float o = lv - P("cthr"), over = o > knee / 2 ? o : o > -knee / 2 ? (o + knee / 2) * (o + knee / 2) / (2 * knee) : 0;
        float t = over * slope; cEnv = t + (t > cEnv ? aa : ar) * (cEnv - t); maxGr = jmax(maxGr, cEnv);
        float g = 1 - wet + wet * mk * Decibels::decibelsToGain(-cEnv);
        d[0][i] *= g; d[1][i] *= g;
      }
      gr = maxGr;
    } else gr = 0;
    if (eq && post) doEq();

    bool harmonics = P("on4") > .5f;
    { dsp::AudioBlock<float> hb = ovs ? os.processSamplesUp(block) : block;
      if (harmonics) { int m = (int)P("smode"); float g = 1 + P("drive") * .06f + 3 * P("sat"), b = P("bias") * .3f + (m == 0 ? .3f : 0);
        auto sh = [m](float v) { return m == 2 ? v / (1 + std::abs(v)) : std::tanh(v); };
        for (size_t c = 0; c < 2; ++c) for (size_t i = 0; i < hb.getNumSamples(); ++i) {
          auto* p = hb.getChannelPointer(c); p[i] = (sh(g * p[i] + b) - sh(b)) / g * (1 + (g - 1) * .4f); } }
      if (ovs) os.processSamplesDown(block); }
    if (harmonics) {
      for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { float y = d[c][i] - dcx[c] + .999f * dcy[c]; dcx[c] = d[c][i]; d[c][i] = dcy[c] = y; }
      run(5, block); run(6, block);
      float w = P("wow") * sr * .002f;
      if (w > 0) for (int i = 0; i < n; ++i) { wph += 1 / sr; if (wph >= 2) wph -= 2;
        float t = MathConstants<float>::twoPi * wph, del = 1 + w * (1 + .8f * std::sin(t * .5f) + .2f * std::sin(t * 7));
        for (int c = 0; c < 2; ++c) { wowR[c].push(d[c][i]); d[c][i] = wowR[c].read(del); } }
    }

    if (P("on5") > .5f) {
      for (int i = 0; i < n; ++i) {
        for (int c = 0; c < 2; ++c) d[c][i] += std::tanh(4 * exhp.processSample(c, d[c][i])) * P("exc") * .2f;
        float mid = (d[0][i] + d[1][i]) * .5f, side = (d[0][i] - d[1][i]) * .5f, w = P("width");
        dbl.push(mid); side = side * (1 + w) + dbl.read(.018f * sr) * w * .4f;
        d[0][i] = mid + side; d[1][i] = mid - side; }
      for (int i = 7; i < 11; ++i) run(i, block);
    }

    bool h = P("on6") > .5f, ch = P("on7") > .5f;
    const char* ints[] { "lint","cint","rint" }; const char* levs[] { "llev","clev","rlev" }; const char* pans[] { "lpan","cpan","rpan" };
    const char* vd[] { "v1det","v2det","v3det" }; const char* vl[] { "v1del","v2del","v3del" }; const char* vp[] { "v1pan","v2pan","v3pan" }; const char* vv[] { "v1lev","v2lev","v3lev" };
    const int steps[] { -7,-4,-2,0,2,4,7 }; float ratio[3], dr[3];
    for (int v = 0; v < 3; ++v) {
      hum[v] = jlimit(-1.f, 1.f, hum[v] + (rnd.nextFloat() - .5f) * .1f);
      semi[v] += .5f * (diatonic(steps[(int)P(ints[v])]) - semi[v]);
      ratio[v] = std::pow(2.f, (semi[v] + hum[v] * .2f * P("human")) / 12);
      dr[v] = std::pow(2.f, P(vd[v]) / 1200); }
    auto pan = [](float* out, float x, float p) { float a = (p + 1) * MathConstants<float>::pi / 4; out[0] += x * std::cos(a); out[1] += x * std::sin(a); };
    for (int i = 0; i < n; ++i) {
      float mono = (d[0][i] + d[1][i]) * .5f, hs[2] {}, cs[2] {};
      cph += P("rate") / sr; cph -= std::floor(cph);
      for (int v = 0; v < 3; ++v) {
        pan(hs, harm[v].tick(mono, ratio[v]) * P(levs[v]), P(pans[v]));
        float del = (P(vl[v]) + 3 * P("depth") * (1 + std::sin(MathConstants<float>::twoPi * (cph + (float)v / 3)))) * .001f * sr;
        float y = chR[v].read(del); chR[v].push(det[v].tick(mono, dr[v]) + y * P("fb"));
        pan(cs, y * P(vv[v]), P(vp[v])); }
      for (int c = 0; c < 2; ++c) d[c][i] += (h ? hs[c] * P("hmix") : 0) + (ch ? cs[c] * P("chmix") : 0);
    }

    mixer.mixWetSamples(block);
    if (!byp) {
      buf.applyGain(Decibels::decibelsToGain(P("outgain")));
      if (P("limon") > .5f) { float top = Decibels::decibelsToGain(P("ceil")), r = coef(P("lrel"));
        for (int i = 0; i < n; ++i) { float pk = jmax(std::abs(d[0][i]), std::abs(d[1][i])), need = pk > top ? top / pk : 1.f;
          lim = jmin(need, 1 + r * (lim - 1)); d[0][i] *= lim; d[1][i] *= lim; } }
    }
    outPk = buf.getMagnitude(0, n);
    for (int i = 0; i < n; ++i) { scope[sp] = (d[0][i] + d[1][i]) * .5f; sp = (sp + 1) & 2047; }
  }

  void set(const char* id, float v) { auto* p = state.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); }
  void preset(int i) {
    undo.beginNewTransaction();
    for (auto& s : specs) set(s.id, s.def);
    if (i == 1) { set("air", 5); set("exc", .4f); set("ratio", 4); set("cmode", 2); set("width", .35f); }
    if (i == 2) { set("on6", 1); set("on7", 1); set("hmix", .45f); set("width", .6f); }
  }
  void getStateInformation(MemoryBlock& m) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, m); }
  void setStateInformation(const void* p, int n) override { if (auto x = getXmlFromBinary(p, n)) state.replaceState(ValueTree::fromXml(*x)); }
  AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const String getName() const override { return "Vox Elevate"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return .5; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const String getProgramName(int) override { return {}; }
  void changeProgramName(int, const String&) override {}
};

struct Look : LookAndFeel_V4 {
  void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& sl) override {
    auto c = Rectangle<int>(x, y, w, h).toFloat().getCentre(); float s = (float)jmin(w, h), r = s * .31f, R = s * .44f, a = a0 + pos * (a1 - a0);
    Path track, arc; track.addCentredArc(c.x, c.y, R, R, 0, a0, a1, true); arc.addCentredArc(c.x, c.y, R, R, 0, a0, a, true);
    g.setColour(Colour(0xff1b1f25)); g.strokePath(track, PathStrokeType(5));
    g.setColour(sl.findColour(Slider::rotarySliderFillColourId)); g.strokePath(arc, PathStrokeType(4));
    g.setGradientFill({ Colour(0xff555c66), c.x, c.y - r, Colour(0xff262a31), c.x, c.y + r, false });
    g.fillEllipse(Rectangle<float>(r * 2, r * 2).withCentre(c));
    g.setColour(Colours::white); g.drawLine({ c.getPointOnCircumference(r * .35f, a), c.getPointOnCircumference(r * .9f, a) }, 3);
  }
};

// Clickable region over the artwork: segmented selector, toggle, or popup list.
struct Hit : Component {
  RangedAudioParameter& par; ParameterAttachment att; std::vector<Rectangle<int>> seg; StringArray names; int mode, val = 0; // 0 toggle, 1 segments, 2 menu
  Hit(Vox& p, const char* id, int m) : par(*p.state.getParameter(id)), att(par, [this](float v) { val = roundToInt(v); repaint(); }, &p.undo), mode(m) {
    if (auto* c = dynamic_cast<AudioParameterChoice*>(&par)) names = c->choices; att.sendInitialUpdate(); }
  void mouseUp(const MouseEvent& e) override {
    if (mode == 0) att.setValueAsCompleteGesture(val ? 0.f : 1.f);
    if (mode == 1) for (size_t i = 0; i < seg.size(); ++i) if (seg[i].contains(e.getPosition())) att.setValueAsCompleteGesture((float)i);
    if (mode == 2) { PopupMenu m; for (int i = 0; i < names.size(); ++i) m.addItem(i + 1, names[i], true, i == val);
      m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [safe = Component::SafePointer<Hit>(this)](int r) { if (safe != nullptr && r > 0) safe->att.setValueAsCompleteGesture((float)r - 1); }); }
  }
};

struct Canvas : Component, private Timer {
  Vox& p; Look look; OwnedArray<Component> items; Image art = ImageCache::getFromMemory(BinaryData::ui_jpeg, BinaryData::ui_jpegSize);
  std::vector<std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment>> sa;
  std::unique_ptr<FileChooser> fc; dsp::FFT fft{11}; float spec[4096] {}; int current = 0;

  Hit* hit(const char* id, int mode, Rectangle<int> r) { auto* h = new Hit(p, id, mode); items.add(h); addAndMakeVisible(h); h->setBounds(r); return h; }
  void segments(const char* id, int y, std::initializer_list<std::pair<int,int>> xs) {
    int x0 = xs.begin()->first, x1 = (xs.end() - 1)->second; auto* h = hit(id, 1, { x0, y - 16, x1 - x0, 32 });
    for (auto& x : xs) h->seg.push_back({ x.first - x0, 0, x.second - x.first, 32 }); }
  void button(int x, int y, int w, int h, std::function<void()> fn) {
    auto* b = new TextButton(); b->setColour(TextButton::buttonColourId, Colours::transparentBlack);
    b->setColour(ComboBox::outlineColourId, Colours::transparentBlack); b->onClick = fn; items.add(b); addAndMakeVisible(b); b->setBounds(x - w / 2, y - h / 2, w, h); }
  void preset(int i) { current = (i + 3) % 3; p.preset(current); }
  void file(bool saving) {
    fc = std::make_unique<FileChooser>(saving ? "Save preset" : "Load preset", File(), "*.vox");
    fc->launchAsync(saving ? FileBrowserComponent::saveMode : FileBrowserComponent::openMode, [this, saving](const FileChooser& c) {
      auto f = c.getResult(); if (f == File()) return;
      if (saving) { if (auto x = p.state.copyState().createXml()) x->writeTo(f.withFileExtension("vox")); }
      else if (auto x = parseXML(f)) if (x->hasTagName("VOX")) p.state.replaceState(ValueTree::fromXml(*x)); }); }

  Canvas(Vox& v) : p(v) {
    setLookAndFeel(&look);
    for (auto& s : specs) {
      String id(s.id);
      if (s.type == 'k' || id.endsWith("int")) { auto* k = new Slider(Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox);
        int d = s.size < 60 ? 48 : s.size; items.add(k); addAndMakeVisible(k); k->setBounds(s.x - d / 2, (id.endsWith("int") ? 517 : s.y) - d / 2, d, d);
        bool amber = id == "drive" || id == "sat" || id == "tilt";
        k->setColour(Slider::rotarySliderFillColourId, Colour(amber ? 0xffffc35c : id == "exc" ? 0xff9a8cff : 0xff6fc3ee));
        k->setPopupDisplayEnabled(true, true, this);
        sa.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state, s.id, *k)); }
    }
    for (int i = 0; i < 7; ++i) { const char* on[] { "on1","on2","on3","on4","on5","on6","on7" }; const int x[] { 308,652,996,1340,1684,2029,2506 };
      hit(on[i], 0, { x[i] - 34, 260, 68, 28 }); }
    hit("noise", 0, { 1692, 88, 150, 28 }); hit("hiss", 0, { 1692, 124, 115, 28 }); hit("os", 0, { 1892, 122, 145, 28 });
    hit("bypass", 0, { 2074, 91, 96, 45 }); hit("phase", 0, { 2400, 91, 46, 45 });
    hit("listen", 0, { 73, 691, 87, 37 }); hit("limon", 0, { 1545, 952, 196, 27 });
    segments("console", 131, { { 1376, 1430 }, { 1432, 1480 }, { 1482, 1530 } });
    segments("smode", 362, { { 1078, 1145 }, { 1145, 1214 }, { 1214, 1365 } });
    segments("cmode", 835, { { 733, 791 }, { 791, 856 }, { 856, 906 } });
    segments("speed", 505, { { 1240, 1270 }, { 1270, 1306 }, { 1306, 1356 } });
    segments("eqpost", 201, { { 854, 902 }, { 902, 956 } });
    hit("key", 2, { 1780, 340, 90, 60 }); hit("scale", 2, { 1870, 340, 170, 60 });
    button(452, 113, 60, 44, [this] { auto now = p.state.copyState(); p.state.replaceState(p.other.createCopy()); p.other = now; });
    button(523, 113, 44, 44, [this] { p.undo.undo(); }); button(568, 113, 44, 44, [this] { p.undo.redo(); });
    button(912, 113, 355, 44, [this, self = Component::SafePointer<Canvas>(this)] { PopupMenu m; const char* n[] { "Lead Vocal - Warm & Present", "Bright Pop Vocal", "Wide Harmony Stack" };
      for (int i = 0; i < 3; ++i) m.addItem(i + 1, n[i], true, i == current);
      m.showMenuAsync({}, [self](int r) { if (self != nullptr && r > 0) self.getComponent()->preset(r - 1); }); });
    button(1128, 113, 42, 44, [this] { file(true); }); button(1181, 113, 42, 44, [this] { file(false); });
    button(1244, 113, 44, 44, [this] { preset(current - 1); }); button(1290, 113, 44, 44, [this] { preset(current + 1); });
    button(2508, 1022, 56, 56, [this] { if (auto* e = findParentComponentOfClass<AudioProcessorEditor>()) e->setSize(e->getWidth() > 1500 ? 1288 : 1932, e->getWidth() > 1500 ? 552 : 828); });
    setSize(2576, 1104); startTimerHz(24);
  }
  ~Canvas() override { setLookAndFeel(nullptr); }
  void timerCallback() override { p.undo.beginNewTransaction(); repaint(); }

  void box(Graphics& g, Rectangle<int> r, uint32 col = 0xff14171c) { g.setColour(Colour(col)); g.fillRoundedRectangle(r.toFloat(), 4); }
  void text(Graphics& g, const String& t, Rectangle<int> r, Colour c, float h = 20) { g.setColour(c); g.setFont(h); g.drawText(t, r, Justification::centred); }
  void bar(Graphics& g, Rectangle<int> r, float v, bool across = false) { box(g, r, 0xff0c0e11); v = jlimit(0.f, 1.f, v); g.setColour(Colour(0xff5fd0a0));
    g.fillRect(across ? r.withWidth((int)(r.getWidth() * v)) : r.withTrimmedTop((int)(r.getHeight() * (1 - v)))); }
  static float level(float pk) { return 1 + Decibels::gainToDecibels(pk) / 60; }

  void paint(Graphics& g) override {
    g.drawImage(art, getLocalBounds().toFloat());
    float rate = p.getSampleRate() > 0 ? (float)p.getSampleRate() : 44100.f;
    // EQ curve
    Rectangle<int> e(424, 326, 244, 222); box(g, e);
    Path curve; for (int i = 0; i <= 120; ++i) { double hz = 20 * std::pow(1000.0, i / 120.0), m = 1;
      for (int k = 0; k < 5; ++k) m *= p.f[k].state->getMagnitudeForFrequency(hz, rate);
      float x = (float)e.getX() + e.getWidth() * i / 120.f, y = (float)e.getCentreY() - (float)Decibels::gainToDecibels(m) * 7;
      i == 0 ? curve.startNewSubPath(x, y) : curve.lineTo(x, y); }
    g.setColour(Colour(0xffffc35c)); g.strokePath(curve, PathStrokeType(3));
    // gain-reduction VU
    box(g, { 812, 330, 130, 105 }, 0xfff3d79a); Point<float> c(877, 430);
    g.setColour(Colours::black); g.drawLine({ c, c.getPointOnCircumference(90, .7f - jmin(20.f, p.gr.load()) * .07f) }, 3); text(g, "GR", { 847, 372, 60, 22 }, Colours::black);
    // key, scale, detected note
    box(g, { 1776, 318, 268, 100 }, 0xff0a1014); const char* nn[] { "C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B" }; int nt = p.note.load();
    text(g, String(nn[(int)p.P("key")]) + (p.P("scale") > .5f ? " MINOR" : " MAJOR"), { 1776, 340, 268, 55 }, Colour(0xff6fe0ee), 46);
    text(g, nt >= 0 ? nn[nt % 12] : "", { 1776, 395, 268, 22 }, Colour(0xffffc35c));
    // chorus fan
    Point<float> o(2320, 505); box(g, { 2140, 330, 360, 178 }, 0xff20252c); Path fan; fan.addCentredArc(o.x, o.y, 172, 172, 0, -1.57f, 1.57f, true);
    g.setColour(Colour(0xff6fe0ee)); g.strokePath(fan, PathStrokeType(3));
    for (const char* id : { "v1pan", "v2pan", "v3pan" }) { auto q = o.getPointOnCircumference(135, p.P(id) * 1.3f);
      g.drawLine({ o, q }, 3); g.fillEllipse(Rectangle<float>(26, 26).withCentre(q)); }
    // selectors (redrawn so the lit item follows the parameter)
    for (auto* i : items) if (auto* h = dynamic_cast<Hit*>(i)) if (h->mode == 1) {
      box(g, h->getBounds(), 0xff1a1e24);
      const char* pp[] { "PRE", "POST" };
      for (size_t k = 0; k < h->seg.size(); ++k) text(g, h->names.isEmpty() ? String(pp[k]) : h->names[(int)k].toUpperCase() + "",
        h->seg[k] + h->getPosition(), (int)k == h->val ? Colour(0xffffc35c) : Colour(0xffaab0ba), 17); }
    // corrected button captions
    box(g, { 2080, 97, 84, 33 }, p.P("bypass") > .5f ? 0xffc0392f : 0xff4a2523); text(g, "BYPASS", { 2080, 97, 84, 33 }, Colours::white);
    box(g, { 77, 695, 79, 29 }, p.P("listen") > .5f ? 0xff2f7a58 : 0xff2b3038); text(g, "Listen", { 77, 695, 79, 29 }, Colours::white);
    // indicator lights
    auto led = [&](int x, int y, const char* id) { g.setColour(p.P(id) > .5f ? Colour(0xffffc35c) : Colour(0xff15181d)); g.fillEllipse((float)x - 8, (float)y - 8, 16, 16); };
    led(1704, 101, "noise"); led(1704, 137, "hiss"); led(1555, 965, "limon"); led(1896, 135, "os"); led(2423, 140, "phase");
    // meters
    float in = level(p.inPk), out = level(p.outPk);
    bar(g, { 2214, 86, 16, 76 }, in); bar(g, { 2238, 86, 16, 76 }, in);
    bar(g, { 254, 532, 19, 163 }, p.dsGr / 10); bar(g, { 1654, 544, 15, 98 }, out); bar(g, { 1675, 544, 15, 98 }, out);
    bar(g, { 1972, 989, 212, 17 }, out, true); bar(g, { 1972, 1035, 212, 17 }, out, true);
    bar(g, { 2378, 986, 14, 90 }, out); bar(g, { 2403, 986, 14, 90 }, out);
    bar(g, { 1939, 91, 98, 17 }, (float)p.load.getLoadAsProportion(), true);
    // spectrum
    box(g, { 30, 952, 1466, 103 }, 0xff0e1116);
    zeromem(spec, sizeof(spec)); for (int i = 0; i < 2048; ++i) spec[i] = p.scope[i] * (.5f - .5f * std::cos(i * .003068f));
    fft.performFrequencyOnlyForwardTransform(spec);
    Path sp; for (int x = 0; x <= 1460; x += 4) { int bin = jlimit(1, 1023, (int)(30 * std::pow(666.f, x / 1460.f) * 2048 / rate));
      float y = jmap(jlimit(-80.f, 0.f, Decibels::gainToDecibels(spec[bin] / 512)), -80.f, 0.f, 1053.f, 955.f);
      x == 0 ? sp.startNewSubPath(32, y) : sp.lineTo(32.f + (float)x, y); }
    g.setColour(Colour(0xff9fc4dd)); g.strokePath(sp, PathStrokeType(2));
  }
  void paintOverChildren(Graphics& g) override { // switch state and dimmed modules
    const char* on[] { "on1","on2","on3","on4","on5","on6","on7" }; const int x[] { 28,372,716,1060,1404,1748,2092 }, w[] { 324,324,324,324,324,324,456 }, sw[] { 308,652,996,1340,1684,2029,2506 };
    for (int i = 0; i < 7; ++i) if (p.P(on[i]) < .5f) { g.setColour(Colour(0x80000000)); g.fillRect(x[i], 295, w[i], 610);
      g.fillEllipse((float)sw[i] - 30, 262, 22, 22); }
  }
};

struct Editor : AudioProcessorEditor {
  Canvas canvas;
  Editor(Vox& p) : AudioProcessorEditor(p), canvas(p) {
    addAndMakeVisible(canvas); setResizable(true, true); setResizeLimits(1030, 442, 2576, 1104);
    getConstrainer()->setFixedAspectRatio(2576.0 / 1104.0); setSize(1288, 552); }
  void resized() override { canvas.setTransform(AffineTransform::scale((float)getWidth() / 2576.f)); }
};
AudioProcessorEditor* Vox::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Vox(); }
