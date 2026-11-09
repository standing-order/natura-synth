#include "seq/ClockMapper.h"
namespace {natura::seq::ClockMapper mapper;}
extern "C" {
int natura_clock_anchor_valid(double milliseconds,double seconds,double now,double current,double baseLatency,double outputLatency){return natura::seq::ClockMapper::anchorValid(milliseconds,seconds,now,current,baseLatency,outputLatency);}

int natura_clock_init(double rate){return mapper.prepare(rate);}
void natura_clock_reset(){mapper.reset();}
void natura_clock_observe(double milliseconds,double seconds){mapper.observe(milliseconds,seconds);}
double natura_clock_timestamp(double frame){return mapper.timestamp(frame);}
}
