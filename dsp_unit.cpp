// 1.
#include "dsp_unit.h"

void dsp_unit::dsp_proc()
{
  // Local variables
  sc_bigint<80>          acc0;
  sc_bigint<80>          acc1;
  bool                tick_in_v;
  bool                clr_in_v;
  bool                filter_cfg_v;
  sc_uint<16>         level0_v;
  sc_uint<16>         level1_v;  
  sc_int<DATABITS>    audio0_in_v;
  sc_int<DATABITS>    audio1_in_v;
  sc_int<DATABITS>    audio0_out_v;
  sc_int<DATABITS>    audio1_out_v;
  
  ///////////////////////////////////////////////////////////
  // Reset Section
  ///////////////////////////////////////////////////////////

 reset_protocol:
  {  
    // 2.
    audio0_out.write(0);
    audio1_out.write(0);
    tick_out.write(0);
  DATA_RESET_LOOP: for (int i=0; i < FILTER_TAPS; ++i)
      {
	data0_r[i] = 0;
	data1_r[i] = 0;
      }
  RESET_WAIT: wait();
  }
  
  ///////////////////////////////////////////////////////////
  // Processing Loop
  ///////////////////////////////////////////////////////////
  
 PROCESS_LOOP: while(true)
    {

      // 3.
      audio0_out_v = 0;
      audio1_out_v = 0;      
      read_inputs(tick_in_v, clr_in_v, filter_cfg_v, level0_v, level1_v, audio0_in_v, audio1_in_v);

    scheduled_region:
      {
	
	// 4.
	if (clr_in_v)
	  {
	    // To do: Reset data registers and outputs to 0
	    audio0_out_v = 0;
	    audio1_out_v = 0;
	    
	    // Loop through all memory slots and fill them with 0
	    for (int i = 0; i < FILTER_TAPS; ++i) {
	        data0_r[i] = 0;
	        data1_r[i] = 0;
	    }
	  }      
	else if (tick_in_v)
	  {
	    if (filter_cfg_v == DSP_FILTER_OFF)	  
	      {
		    // To do: Bypass filters
            // Drop input into 80-bit bucket and shift 31 bits
            acc0 = ((sc_bigint<80>)audio0_in_v) << 31;
            acc1 = ((sc_bigint<80>)audio1_in_v) << 31;	      
	      }
	    else
	      {
		    // To do: Execute filters
		    // 1. Shift the conveyor belt
		    for (int i = FILTER_TAPS - 1; i > 0; --i) {
		        data0_r[i] = data0_r[i-1];
		        data1_r[i] = data1_r[i-1];
		    }
		    
		    // 2. Put the newest audio sample onto the start of the belt
		    data0_r[0] = audio0_in_v;
		    data1_r[0] = audio1_in_v;

		    // 3. Multiply and Accumulate (MAC) loop
		    acc0 = 0;
		    acc1 = 0;
		    for (int i = 0; i < FILTER_TAPS; ++i) {
		        acc0 += (sc_bigint<80>)data0_r[i] * (sc_bigint<80>)dsp_regs_r[i].read();
		        acc1 += (sc_bigint<80>)data1_r[i] * (sc_bigint<80>)dsp_regs_r[i + FILTER_TAPS].read();
		    }
	      }
	    
	    // To do: Scale outputs
	    // 1. Clip the levels to max 1.0 (0x8000)
	    if (level0_v > 0x8000) level0_v = 0x8000;
	    if (level1_v > 0x8000) level1_v = 0x8000;

	    // 2. Multiply accumulator by level and shift right by 46 bits
        
	    audio0_out_v = (acc0 * level0_v) >> 46;
	    audio1_out_v = (acc1 * level1_v) >> 46;
	  }
	
      }
      
      // 5.
      write_outputs(audio0_out_v, audio1_out_v);
    }
  
}


// 6.
#pragma design modulario<in>
void dsp_unit::read_inputs(bool &tick, bool &clr, bool &filter,
			   sc_uint<16> &level0,   sc_uint<16> &level1,
			   sc_int<DATABITS> &audio0, sc_int<DATABITS> &audio1)
{
 input_protocol: {  
  INPUT_LOOP: do {
      wait();
      tick = tick_in.read();
      clr =  clr_in.read();
    } while (!tick && !clr); 
    audio0 = audio0_in.read();	  
    audio1 = audio1_in.read();
    filter = filter_r.read();
    level0 = level0_r.read();
    level1 = level1_r.read();
  }
}

// 7.
#pragma design modulario<out>
void dsp_unit::write_outputs(sc_int<DATABITS> dsp0, sc_int<DATABITS> dsp1)
{
 output_protocol: {
    tick_out.write(1);
    audio0_out.write(dsp0);
    audio1_out.write(dsp1);
    wait();
    tick_out.write(0);
  }
}

// 8.
void dsp_unit::regs_proc()
{
  sc_uint<32>             level_reg;
  sc_bv<DSP_REGISTERS*32> dsp_regs;

  if (rst_n.read() == 0)
    {
    COEFF_RESET_LOOP: for (int i=0; i < DSP_REGISTERS; ++i)
	{
	  dsp_regs_r[i].write(0);
	}
      level0_r.write(0);
      level1_r.write(0);
      filter_r.write(0);
    }
  else
    {
      if (cfg_in.read())
	{
	  sc_uint<32> cfg_reg;
	  cfg_reg = cfg_reg_in.read();		  
	  filter_r.write(cfg_reg[CFG_FILTER]);
	  dsp_regs = dsp_regs_in.read();
	COEFF_WRITE_LOOP: for (int i=0; i < DSP_REGISTERS; ++i)
	    {
	      sc_int<32> c;
	      c = dsp_regs.range((i+1)*32-1, i*32).to_int();
	      dsp_regs_r[i].write(c);
	    }
	}
      else if (level_in.read())
	{
	  level_reg = level_reg_in.read();
	  level0_r.write(level_reg.range(15,0).to_uint());
	  level1_r.write(level_reg.range(31,16).to_uint());
	}
    }
}

#if defined(MTI_SYSTEMC)
SC_MODULE_EXPORT(dsp_unit);
#endif

