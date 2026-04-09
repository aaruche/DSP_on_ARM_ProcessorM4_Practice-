
#include "stm32l4xx.h"
#include "signals.h"
#include "uart.h"
#include <stdio.h>
#include "arm_math.h"
#include "systick.h"

extern float _5hz_signal[HZ_5_SIG_LEN];
extern float32_t input_Signal_f32_1kHz_15kHz[KHZ1_15_SIG_LEN];
extern float32_t  impulse_response[IMP_RSP_LENGTH] ;			// Kernel with cutoff freq of 6KHz ie signal below 6Khz will pass through but not signal over 6KHz

float32_t output_sig_arr[KHZ1_15_SIG_LEN + IMP_RSP_LENGTH - 1 ]; // our output signal

// DFT : Signal converted to real x and Imaginary x
float REX[KHZ1_15_SIG_LEN/2] ;
float IMX[KHZ1_15_SIG_LEN/2] ;


float g_in_sig_smple; 							// input signal sample
float g_imp_rsp_smple; 							// for plottng impulse response

static void plot_input_signal(void);
static void serial_plot_input_sig(void);
static void plot_impulse_response(void);
static void serial_plot_impulse_response(void);
static void serial_plot_output_sig(void);
//-------------------DFT----------------
void convolution (float32_t * sig_src_arr,
				  float32_t * sig_dst_arr,
				  float32_t * imp_response_arr,
				  uint32_t sig_src_length,
				  uint32_t imp_response_length );

void calc_sig_dft(float32_t * sig_src_arr,
				  float32_t * sig_dst_rex_arr,
				  float32_t * sig_dst_imx_arr,
				  uint32_t sig_length);
void serial_plot_rex (void);
void get_dft_output_mag(void);
//-----------------------------------------

static void pseudo_dly(int dly) ;
static void fpu_enable (void);

//FOR SYSTICK TIMER ( CHECKING THE PERFORMENCE OF THE SIGNALS)
uint32_t g_before, g_after, g_time_taken;
float32_t g_seconds, g_miliseconds;
const float SINGLE_CYCLE = 0.00000000025; 			// 0.24 ns in a single cycle, HOW? -> 1/40Mhz
const int SEC_TO_MSEC = 1000; 						// 1 sec is 1000ms

int main()
{

	//enable FPU
 	fpu_enable();

	// Initialise the UART
	uart_tx_init();

	// initialise systick counter
	systick_counter_init();

//	g_before = SysTick->VAL;

	convolution ((float32_t *) input_Signal_f32_1kHz_15kHz,
					  (float32_t *) output_sig_arr,
					  (float32_t *) impulse_response,
					  (uint32_t) HZ_5_SIG_LEN,
					  (uint32_t) IMP_RSP_LENGTH );


	calc_sig_dft((float32_t *) input_Signal_f32_1kHz_15kHz,
					  (float32_t * )REX,
					  (float32_t * )IMX,
					  (uint32_t) KHZ1_15_SIG_LEN);

	get_dft_output_mag();



    while(1)
    {

    	serial_plot_rex ();

    }
}

// 3. to get the magnitude for the plots
void get_dft_output_mag(void)
{
	for (int j = 0; j<KHZ1_15_SIG_LEN/2 ; j++ )
	{
		REX[j] = fabs(REX[j]);
	}
}

// 2. FFT PLOTTER
void serial_plot_rex (void)
{
	for (int j = 0; j<KHZ1_15_SIG_LEN/2 ; j++ )
	{
		printf(" %f\r\n", REX[j]);
		pseudo_dly(10000);

	}
}

// 1. FFT ALGORITHM
void calc_sig_dft(float32_t * sig_src_arr,
				  float32_t * sig_dst_rex_arr,
				  float32_t * sig_dst_imx_arr,
				  uint32_t sig_length)
{
	int i,j,k;
	// Clear o/p signal buffer
		for (j = 0; j<sig_length/2 ; j++ )
		{
			sig_dst_rex_arr[j] = 0;
			sig_dst_imx_arr[j] = 0;
		}

		for (k = 0; k < sig_length/2; k++)
		{
			for(i = 0; i < sig_length; i++)
			{
				sig_dst_rex_arr[k] = sig_dst_rex_arr[k] + sig_src_arr[i]*cos(2*PI*k*i/sig_length) ;
				sig_dst_imx_arr[k] = sig_dst_imx_arr[k] + sig_src_arr[i]*sin(2*PI*k*i/sig_length) ;
			}
		}


}

// CONVOLUTION ALGORITHM
void convolution (float32_t * sig_src_arr,
				  float32_t * sig_dst_arr,
				  float32_t * imp_response_arr,
				  uint32_t sig_src_length,
				  uint32_t imp_response_length )
{
	uint32_t i,j;
	uint32_t sig_dst_length = sig_src_length + imp_response_length - 1;  // Finding O/P signal length

	// Clear o/p signal buffer
	for (i = 0; i<sig_dst_length ; i++ )
	{
		sig_dst_arr[i] = 0;
	}

	 // Perform CONVOLUTION
	for (i = 0; i<sig_src_length ; i++ )
	{
		for (j = 0; j<imp_response_length ; j++ ) // inner loop is for impulse response
		{
			sig_dst_arr[i+j] = sig_dst_arr[i+j] + sig_src_arr[i] * imp_response_arr[j] ;
		}
	}
}

static void fpu_enable (void)
{
	// Enabling FLoating pint Unit: Enable CP10 and CP 11 -> Full Access
	// SCB->CPACR |= ((3UL << 10*2) |(3UL << 11*2) );
	// OR (Same logic)
		SCB->CPACR |= (1U << 20);
		SCB->CPACR |= (1U << 21);
		SCB->CPACR |= (1U << 22);
		SCB->CPACR |= (1U << 23);
}

static void plot_impulse_response(void)
{
	for (int i= 0 ; i< IMP_RSP_LENGTH; i++)
	{
		g_imp_rsp_smple = impulse_response[i];
		pseudo_dly(9000);
	}
}

static void serial_plot_impulse_response(void)
{
	for (int i= 0 ; i< IMP_RSP_LENGTH; i++)
	{
		printf("%f \r\n",impulse_response[i]);
		pseudo_dly(9000);
	}
}

static void plot_input_signal(void)
{
	for (int i= 0 ; i< KHZ1_15_SIG_LEN; i++)
	{
		g_in_sig_smple = input_Signal_f32_1kHz_15kHz[i];
		pseudo_dly(9000); 					// when we get one sample then we give a delay
	}

}

static void serial_plot_input_sig(void)
{
	for (int i= 0 ; i< KHZ1_15_SIG_LEN; i++)
	    		{
	    			printf("%f \r\n", input_Signal_f32_1kHz_15kHz[i]);
	    			pseudo_dly(9000); 					// when we get one sample then we give a delay
	    		}
}


// FOR PLOTTING THE CONVOULION O/P on Serial Plotter
static void serial_plot_output_sig(void)
{
	for (int i= 0 ; i< KHZ1_15_SIG_LEN + IMP_RSP_LENGTH - 1; i++)
	    		{
	    			printf("%f \r\n", output_sig_arr[i]);
	    			pseudo_dly(9000); 					// when we get one sample then we give a delay
	    		}
}

static void pseudo_dly(int dly) 			// creates an informal/inaccurate delay
{
	for (int i = 0 ; i < dly ; i ++ );
}

