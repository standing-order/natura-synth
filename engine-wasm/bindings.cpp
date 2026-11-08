#include "Engine.h"
namespace { natura::Engine engine; }
extern "C" {
int natura_init(double rate) { return engine.prepare(rate); }
int natura_set_parameter(unsigned index, float value) { return engine.setParameter(index, value); }
void natura_set_power(int enabled) { engine.setPower(enabled != 0); }
int natura_render(unsigned frames) { return engine.render(frames); }
const float* natura_left() { return engine.left(); }
const float* natura_right() { return engine.right(); }
float natura_peak() { return engine.peak(); }
float natura_rms() { return engine.rms(); }
}
