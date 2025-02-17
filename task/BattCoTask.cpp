#include "globalval.h"

void BATTCO_Task(void *pvParameters)
{
	while (1)
	{
		gbattco.Batt_Co();
		vTaskDelay(200 / portTICK_RATE_MS);
	}
}
