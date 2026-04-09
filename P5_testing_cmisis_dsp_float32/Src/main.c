
#include "stm32l4xx.h"
#include "signals.h"
#include "uart.h"
#include <stdio.h>
#include "arm_math.h"

extern float _5hz_signal[HZ_5_SIG_LEN];
extern float32_t input_Signal_f32_1kHz_15kHz[KHZ1_15_SIG_LEN];
extern float32_t  impulse_response[IMP_RSP_LENGTH] ;			// Kernel with cutoff freq of 6KHz ie signal below 6Khz will pass through but not signal over 6KHz


float g_in_sig_smple; 					// input signal sample
float g_imp_rsp_smple; 						// for plottng impulse response

static void plot_input_signal(void);
static void serial_plot_input_sig(void);
static void plot_impulse_response(void);
static void serial_plot_impulse_response(void);

static void pseudo_dly(int dly) ;
static void fpu_enable (void);


int main()
{

	//enable FPU
	fpu_enable();

	// Initialise the UART
	uart_tx_init();


    while(1)
    {
    		serial_plot_impulse_response();
//    		serial_plot_input_sig();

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

static void pseudo_dly(int dly) 			// creates an informal/inaccurate delay
{
	for (int i = 0 ; i < dly ; i ++ );
}

