#include "hr_logic.h"

// Variabile globale per il DC stimato
static int32_t RED_dc_estimate = 0;
static int32_t IR_dc_estimate = 0;
int16_t cbuf[32];
uint8_t offset = 0;


static const uint16_t FIRCoeffs[12] = {172, 321, 579, 927, 1360, 1858, 2390, 2916, 3391, 3768, 4012, 4096};
int32_t mul16(int16_t x, int16_t y)
{
  return((long)x * (long)y);
}

static int16_t averageDCEstimator(int32_t *p, uint16_t x)
{
    *p += ((((long) x << 15) - *p) >> 4);
    return (*p >> 15);
}
int16_t lowPassFIRFilter(int16_t din)
{  
  cbuf[offset] = din;

  int32_t z = mul16(FIRCoeffs[11], cbuf[(offset - 11) & 0x1F]);
  
  for (uint8_t i = 0 ; i < 11 ; i++)
  {
    z += mul16(FIRCoeffs[i], cbuf[(offset - i) & 0x1F] + cbuf[(offset - 22 + i) & 0x1F]);
  }

  offset++;
  offset %= 32; //Wrap condition

  return(z >> 15);
}
// Funzione per ottenere la parte AC del segnale
int16_t get_RED_AC(uint32_t sample) {
    int16_t dc_estimate = averageDCEstimator(&RED_dc_estimate, sample);
    return lowPassFIRFilter(sample - dc_estimate);
}


int16_t get_IR_AC(uint32_t sample) {
    int16_t dc_estimate = averageDCEstimator(&IR_dc_estimate, sample);
    return lowPassFIRFilter(sample - dc_estimate);
}


