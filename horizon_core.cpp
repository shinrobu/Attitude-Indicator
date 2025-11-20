#include "chu_init.h"

class HorizonCore {
public:
   // register map
   enum {
      BYPASS_REG = 0x2000,  /* <- bypass control register */
	  INTERCEPT_REG = 0x2001,
	  SLOPE_REG = 0x2002,
	  NEGATIVE_REG = 0x2003
   };

   HorizonCore(uint32_t core_base_addr) {
	   base_addr = core_base_addr;
   }
   ~HorizonCore() { }

   void set_slope(float slope) {
	   if (slope > 2000) slope = 2000;
	   if (slope < -2000) slope = -2000;
	   io_write(base_addr, SLOPE_REG, (int)(slope * (slope < 0 ? -64 : 64)));
	   io_write(base_addr, NEGATIVE_REG, (slope < 0 ? 1 : 0));
   }
   void set_intercept(int intercept) {
	   io_write(base_addr, INTERCEPT_REG, intercept);
   }

   /**
    * enable/disable core bypass
    * @param by 1: bypass current core; 0: not bypass
    *
    */
   void bypass(int bypass) {
	   io_write(base_addr, BYPASS_REG, bypass);
   }

private:
   uint32_t base_addr;
};
