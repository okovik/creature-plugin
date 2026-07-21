#include "CreatureDSP.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
uint16_t u16(std::istream& s) { uint16_t v{}; s.read(reinterpret_cast<char*>(&v), 2); return v; }
uint32_t u32(std::istream& s) { uint32_t v{}; s.read(reinterpret_cast<char*>(&v), 4); return v; }
void put16(std::ostream& s, uint16_t v) { s.write(reinterpret_cast<const char*>(&v), 2); }
void put32(std::ostream& s, uint32_t v) { s.write(reinterpret_cast<const char*>(&v), 4); }

struct Wav { uint32_t rate{}; uint16_t channels{}; std::vector<float> samples; };

Wav readWav(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open input");
    char id[4]; in.read(id, 4); (void)u32(in); char wave[4]; in.read(wave, 4);
    if (std::memcmp(id, "RIFF", 4) || std::memcmp(wave, "WAVE", 4)) throw std::runtime_error("Not RIFF/WAVE");
    uint16_t format=0, channels=0, bits=0; uint32_t rate=0; std::vector<char> data;
    while (in.read(id, 4)) {
        const uint32_t size = u32(in);
        if (!std::memcmp(id, "fmt ", 4)) {
            format=u16(in); channels=u16(in); rate=u32(in); (void)u32(in); (void)u16(in); bits=u16(in);
            if (size > 16) in.seekg(size - 16, std::ios::cur);
        } else if (!std::memcmp(id, "data", 4)) {
            data.resize(size); in.read(data.data(), size);
        } else in.seekg(size, std::ios::cur);
        if (size & 1) in.seekg(1, std::ios::cur);
    }
    // ffmpeg commonly writes stereo float as WAVE_FORMAT_EXTENSIBLE (0xfffe).
    if ((format != 3 && format != 0xfffe) || bits != 32 || channels < 1 || channels > 2 || data.empty())
        throw std::runtime_error("Expected mono/stereo 32-bit float WAV");
    Wav w{rate,channels,{}}; w.samples.resize(data.size()/sizeof(float));
    std::memcpy(w.samples.data(),data.data(),data.size()); return w;
}

void writeWav(const std::string& path, const Wav& w) {
    std::ofstream out(path, std::ios::binary); const uint32_t bytes=w.samples.size()*sizeof(float);
    out.write("RIFF",4); put32(out,36+bytes); out.write("WAVEfmt ",8); put32(out,16);
    put16(out,3); put16(out,w.channels); put32(out,w.rate); put32(out,w.rate*w.channels*4);
    put16(out,w.channels*4); put16(out,32); out.write("data",4); put32(out,bytes);
    out.write(reinterpret_cast<const char*>(w.samples.data()),bytes);
}
}

int main(int argc, char** argv) try {
    if (argc != 3) { std::cerr << "usage: creature_render input-f32.wav output.wav\n"; return 2; }
    auto wav=readWav(argv[1]); const int frames=wav.samples.size()/wav.channels;
    std::vector<float> left(frames),right(frames);
    for(int i=0;i<frames;++i){left[i]=wav.samples[i*wav.channels]; right[i]=wav.channels>1?wav.samples[i*2+1]:left[i];}
    creature::CreatureDSP dsp; dsp.prepare(wav.rate,512,wav.channels);
    creature::Parameters p; p.mix=1; p.carrierTranspose=-24; p.formantShift=-2.3f; p.bands=48;
    p.air=.2f; p.glass=.14f; p.outputDb=-5; dsp.setParameters(p);
    for(int at=0;at<frames;at+=512){int n=std::min(512,frames-at);float* ptrs[]={left.data()+at,right.data()+at};dsp.process(ptrs,wav.channels,n);}
    for(int i=0;i<frames;++i){wav.samples[i*wav.channels]=left[i];if(wav.channels>1)wav.samples[i*2+1]=right[i];}
    writeWav(argv[2],wav); std::cout<<"rendered "<<frames<<" frames, last pitch "<<dsp.trackedFrequencyHz()<<" Hz\n";
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
