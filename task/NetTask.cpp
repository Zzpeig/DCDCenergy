#include "globalval.h"
void Net_Task(void * pvParameters)
{ 

    while(1)
	{ 

		if(ptcp->checkConnet())
		  ptcp->OnTick(ipPort, &ptcp->m_rxinfo);
		
	   vTaskDelay(200 / portTICK_RATE_MS);
	}

}
