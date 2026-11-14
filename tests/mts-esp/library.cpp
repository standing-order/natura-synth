#include <array>
#include <cmath>
namespace {
const auto global=[] {std::array<double,128> a{};for(unsigned n=0;n<128;n++)a[n]=432*std::exp2((double(n)-69)/12);return a;}();
const auto channels=[] {std::array<std::array<double,128>,16> a{};for(unsigned c=0;c<16;c++)for(unsigned n=0;n<128;n++)a[c][n]=(444+c)*std::exp2((double(n)-69)/12);return a;}();
}
extern "C" {
void MTS_RegisterClient(){}
void MTS_DeregisterClient(){}
bool MTS_HasMaster(){return true;}
int MTS_GetVersionNumber(){return 0x00010003;}
const double* MTS_GetTuningTable(){return global.data();}
const double* MTS_GetMultiChannelTuningTable(signed char channel){return channel>=0&&channel<16?channels[channel].data():nullptr;}
bool MTS_UseMultiChannelTuning(signed char channel){return channel>=0&&channel<16;}
bool MTS_ShouldFilterNote(char note,signed char){return note==60;}
bool MTS_ShouldFilterNoteMultiChannel(char note,signed char channel){return note==61&&channel==1;}
const char* MTS_GetScaleName(){return "Natura isolated test master";}
}
