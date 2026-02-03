#include "softdraw/softdraw.h"
#include "graphics/graphics.h"

#include "battery.h"
#include "headphones.h"

#include <Windows.h>
#include <Psapi.h>

static uint32_t getSystrayPos()
{
	// Get taskbar window handle, then get tray window handle
	HWND taskHwnd = FindWindowA("Shell_TrayWnd", NULL);
	HWND trayHwnd = FindWindowExA(taskHwnd, NULL, "TrayNotifyWnd", NULL);

	RECT rect;
	GetWindowRect(trayHwnd, &rect);
	return rect.left;
}

static uint32_t getLocalTime()
{
	SYSTEMTIME time = { 0 };
	GetLocalTime(&time);

	if (time.wHour > 12)
		time.wHour -= 12;

	uint32_t ret = 0;
	ret += time.wSecond;
	ret += time.wMinute * 100;
	ret += time.wHour * 10000;
	return ret;
}

static uint32_t getCPUUsage()
{
	static FILETIME lidle = { 0 }, lkernel = { 0 }, luser = { 0 };
	static uint64_t lastTime = 0;
	static uint32_t last = 0;

	lastTime = (lastTime + 1) % 10;
	if (lastTime == 0)
	{
		FILETIME idle, kernel, user;
		GetSystemTimes(&idle, &kernel, &user);

		uint64_t iticks = (*(uint64_t*)(&idle)) - (*(uint64_t*)(&lidle));
		uint64_t kticks = (*(uint64_t*)(&kernel)) - (*(uint64_t*)(&lkernel));
		uint64_t uticks = (*(uint64_t*)(&user)) - (*(uint64_t*)(&luser));
		
		uint64_t total = kticks + uticks;

		lidle = idle;
		lkernel = kernel;
		luser = user;

		if (total)
			last = 100 - iticks * 100 / total;
	}

	return last;
}

static void drawTimeDisplay(sft_window* window, uint32_t time)
{
	uint32_t color = rgba(0xBF, 0xBF, 0xBF, 0xFF);
	uint32_t colorCh = rgba(0xFF, 0xFF, 0xFF, 0xFF);

	static char ltime0 = 0;
	static char ltime1 = 0;
	static char ltime2 = 0;
	static char ltime3 = 0;
	static char ltime4 = 0;
	static char ltime5 = 0;

	char time0 = '0' + time / 100000 % 10;
	char time1 = '0' + time / 10000 % 10;
	char time2 = '0' + time / 1000 % 10;
	char time3 = '0' + time / 100 % 10;
	char time4 = '0' + time / 10 % 10;
	char time5 = '0' + time / 1 % 10;

	bool changed0 = (time0 != ltime0);
	bool changed1 = (time1 != ltime1);
	bool changed2 = (time2 != ltime2);
	bool changed3 = (time3 != ltime3);
	bool changed4 = (time4 != ltime4);
	bool changed5 = (time5 != ltime5);

	static bool lchanged0 = false;
	static bool lchanged1 = false;
	static bool lchanged2 = false;
	static bool lchanged3 = false;
	static bool lchanged4 = false;
	static bool lchanged5 = false;


	drawChar(window->frameBuf,  0, 15, 1, (changed0 || lchanged0 ? colorCh : color), time0);
	drawChar(window->frameBuf, 11, 15, 1, (changed1 || lchanged1 ? colorCh : color), time1);
	if (!(changed5 || lchanged5))
		drawChar(window->frameBuf, 18, 12, 1, colorCh, ':');
	drawChar(window->frameBuf, 25, 15, 1, (changed2 || lchanged2 ? colorCh : color), time2);
	drawChar(window->frameBuf, 36, 15, 1, (changed3 || lchanged3 ? colorCh : color), time3);
	if (!(changed5 || lchanged5))
		drawChar(window->frameBuf, 43, 12, 1, colorCh, ':');
	drawChar(window->frameBuf, 50, 15, 1, (changed4 || lchanged4 ? colorCh : color), time4);
	drawChar(window->frameBuf, 61, 15, 1, (changed5 || lchanged5 ? colorCh : color), time5);

	ltime0 = time0;
	ltime1 = time1;
	ltime2 = time2;
	ltime3 = time3;
	ltime4 = time4;
	ltime5 = time5;

	lchanged0 = changed0;
	lchanged1 = changed1;
	lchanged2 = changed2;
	lchanged3 = changed3;
	lchanged4 = changed4;
	lchanged5 = changed5;
}

static void drawBatteryDisplay(sft_window* window, uint32_t charge, bool isCharging)
{
	static int scrollTicks = 0;
	static int scrollPos = 0;
	static int wait = 0;

	uint32_t color = 0;
	uint32_t colorCh = 0;
	if (isCharging)
	{
		color = rgba(0x00, 0xBF, 0x00, 0xFF);
		colorCh = rgba(0x3F, 0xFF, 0x3F, 0xFF);
	}
	else
	{
		color = rgba(0x9F, 0x9F, 0x9F, 0xFF);
		colorCh = rgba(0xFF, 0xFF, 0xFF, 0xFF);
	}

	if (charge < 10000)
	{
		scrollTicks = 0;
		scrollPos = 0;
		wait = 5;

		static char lcharge0 = 0;
		static char lcharge1 = 0;
		static char lcharge2 = 0;
		static char lcharge3 = 0;

		char charge0 = '0' + charge / 1000 % 10;
		char charge1 = '0' + charge / 100 % 10;
		char charge2 = '0' + charge / 10 % 10;
		char charge3 = '0' + charge / 1 % 10;

		bool changed0 = (charge0 != lcharge0);
		bool changed1 = (charge1 != lcharge1);
		bool changed2 = (charge2 != lcharge2);
		bool changed3 = (charge3 != lcharge3);

		static bool lchanged0 = false;
		static bool lchanged1 = false;
		static bool lchanged2 = false;
		static bool lchanged3 = false;

		drawChar(window->frameBuf, 25, 0, 1, (changed0 || lchanged0 ? colorCh : color), charge0);
		drawChar(window->frameBuf, 36, 0, 1, (changed1 || lchanged1 ? colorCh : color), charge1);
		drawChar(window->frameBuf, 43, 0, 1, colorCh, '.');
		drawChar(window->frameBuf, 50, 0, 1, (changed2 || lchanged2 ? colorCh : color), charge2);
		drawChar(window->frameBuf, 61, 0, 1, (changed3 || lchanged3 ? colorCh : color), charge3);
		drawChar(window->frameBuf, 72, 0, 1, color, '%');

		lcharge0 = charge0;
		lcharge1 = charge1;
		lcharge2 = charge2;
		lcharge3 = charge3;

		lchanged0 = changed0;
		lchanged1 = changed1;
		lchanged2 = changed2;
		lchanged3 = changed3;
	}
	else
	{
		const char* fullStr = NULL;
		int fullStrLen = 0;
		int waitPos = 8;
		
		if (charge == -1) // no battery
		{
			color = rgba(0xBF, 0x00, 0x00, 0xFF);
			fullStr = "INSERT BATTERY  ";
			fullStrLen = 16;
			waitPos = 0;
		}
		else
		{
			fullStr = "BATTERY FULL!  ";
			fullStrLen = 15;
			waitPos = 8;
		}

		scrollTicks++;

		if (scrollTicks % 2 == 0)
		{
			if (wait)
			{
				--wait;
			}
			else
			{
				scrollPos = (scrollPos + 1) % (fullStrLen);
				if (scrollPos == waitPos)
					wait = 5;
			}
		}

		drawChar(window->frameBuf,  0, 0, 1, color, fullStr[(scrollPos + 0) % fullStrLen]);
		drawChar(window->frameBuf, 11, 0, 1, color, fullStr[(scrollPos + 1) % fullStrLen]);
		drawChar(window->frameBuf, 25, 0, 1, color, fullStr[(scrollPos + 2) % fullStrLen]);
		drawChar(window->frameBuf, 36, 0, 1, color, fullStr[(scrollPos + 3) % fullStrLen]);
		drawChar(window->frameBuf, 50, 0, 1, color, fullStr[(scrollPos + 4) % fullStrLen]);
		drawChar(window->frameBuf, 61, 0, 1, color, fullStr[(scrollPos + 5) % fullStrLen]);
		drawChar(window->frameBuf, 72, 0, 1, color, fullStr[(scrollPos + 6) % fullStrLen]);
	}
}

static uint32_t colorLerp(uint32_t a, uint32_t b, float v)
{
	uint32_t ret = 0;
	ret |= (uint32_t)((a >> 24 & 0xFF) * v + (b >> 24 & 0xFF) * (1.f - v)) << 24;
	ret |= (uint32_t)((a >> 16 & 0xFF) * v + (b >> 16 & 0xFF) * (1.f - v)) << 16;
	ret |= (uint32_t)((a >>  8 & 0xFF) * v + (b >>  8 & 0xFF) * (1.f - v)) <<  8;
	ret |= (uint32_t)((a >>  0 & 0xFF) * v + (b >>  0 & 0xFF) * (1.f - v)) <<  0;
	return ret;
}

static void drawCPU(sft_window* window, uint32_t usage)
{
	uint32_t color = colorLerp(rgba(0xFF, 0x00, 0x00, 0xFF), 
		rgba(0xFF, 0xFF, 0xFF, 0xFF), usage / 100.f);

	if (usage / 100)
		drawChar(window->frameBuf,  89, 0, 1, color, '0' + usage / 100 % 10);
	if (usage / 10)
		drawChar(window->frameBuf, 100, 0, 1, color, '0' + usage / 10 % 10);
	drawChar(window->frameBuf, 111, 0, 1, color, '0' + usage / 1 % 10);
}

static void drawMem(sft_window* window, uint32_t usage)
{
	uint32_t color = colorLerp(rgba(0xFF, 0x00, 0x00, 0xFF), 
		rgba(0xFF, 0xFF, 0xFF, 0xFF), usage / 100.f);

	if (usage / 100)
		drawChar(window->frameBuf,  89, 15, 1, color, '0' + usage / 100 % 10);
	if (usage / 10)
		drawChar(window->frameBuf, 100, 15, 1, color, '0' + usage / 10 % 10);
	drawChar(window->frameBuf, 111, 15, 1, color, '0' + usage / 1 % 10);
}


static int shouldShowClose()
{
	static int shiftCount = 0;
	static uint64_t lastTime = 0;
	
	if (sft_input_keyPressed(sft_key_Shift) && shiftCount < 3)
	{
		++shiftCount;
		lastTime = sft_timer_now();
	}
	else if (sft_input_keyPressed(sft_key_Control) && shiftCount >= 3)
	{
		++shiftCount;
		lastTime = sft_timer_now();
	}
	else
	{
		if (sft_toMILLISEC(sft_timer_now() - lastTime) >= 2000)
			shiftCount = 0;
	}

	return max(0, shiftCount - 2);
}

static bool drawExit(sft_window* window, int closeCount)
{
	static int lastCount = 0;

	if (closeCount > 3 && lastCount > 3)
	{
		static int scrollTicks = 0;
		static int scrollPos = 0;
		const char* fullStr = "GOODBYE       ";
		int fullStrLen = 14;

		drawChar(window->frameBuf,  0, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 0) % fullStrLen]);
		drawChar(window->frameBuf, 11, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 1) % fullStrLen]);
		drawChar(window->frameBuf, 25, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 2) % fullStrLen]);
		drawChar(window->frameBuf, 36, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 3) % fullStrLen]);
		drawChar(window->frameBuf, 50, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 4) % fullStrLen]);
		drawChar(window->frameBuf, 61, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 5) % fullStrLen]);
		drawChar(window->frameBuf, 72, 0, 1, rgba(0xFF, 0xBF, 0x00, 0xFF), fullStr[(scrollPos + 6) % fullStrLen]);
		
		scrollTicks++;
		if (scrollTicks % 2 == 0)
			scrollPos = (scrollPos + 1) % (fullStrLen);

		if (scrollPos == 7)
			return true;
	}
	else
	{
		uint32_t color = rgba(0xFF, 0xBF, 0x00, 0xFF);
		uint32_t colorCh = rgba(0xFF, 0x00, 0x00, 0xFF);

		drawChar(window->frameBuf,  0, 0, 1, colorCh, 'E');
		drawChar(window->frameBuf, 11, 0, 1, colorCh, 'X');
		drawChar(window->frameBuf, 25, 0, 1, colorCh, 'I');
		drawChar(window->frameBuf, 36, 0, 1, colorCh, 'T');
		drawChar(window->frameBuf, 43, -3, 1, colorCh, ':');
		drawChar(window->frameBuf, 50, -2, 1, (lastCount != closeCount && closeCount > 1 ? color : colorCh), closeCount > 1 ? 'X' : '_');
		drawChar(window->frameBuf, 61, -2, 1, (lastCount != closeCount && closeCount > 2 ? color : colorCh), closeCount > 2 ? 'X' : '_');
		drawChar(window->frameBuf, 72, -2, 1, (lastCount != closeCount && closeCount > 3 ? color : colorCh), closeCount > 3 ? 'X' : '_');

	}

	lastCount = closeCount;

	return false;
}


int main()
{
	sft_init();

	uint32_t width = 125;
	uint32_t height = 30;
	sft_window* window = sft_window_open("", width, height, 
		getSystrayPos() - width, sft_screenHeight() - height,
		sft_flag_noresize | sft_flag_borderless | sft_flag_syshide | 
		sft_flag_passthru | sft_flag_topmost);

	BatteryInfo_array batteries = getBatteries();

	sft_image headphoneImg = loadImage("res/headphones.png");
	sft_image noheadphoneImg = loadImage("res/noheadphones.png");
	sft_image cpumemImg = loadImage("res/cpumem.png");

	uint64_t lastTime = sft_timer_now();

	HPHandles headphoneData = initHeadphones();

	bool running = true;
	while (running)
	{
		sft_input_update();
		int closeCount = shouldShowClose();

		if (!sft_window_update(window))
			running = false;

		sft_window_setTopmost(window, true);
		sft_window_setPos(window, getSystrayPos() - width, sft_screenHeight() - height);
		
		if (sft_timer_msPassed(&lastTime, 100))
		{
			updateBatteries(&batteries);
			updateHeadphones(headphoneData);

			clearScreen(window->frameBuf, 0);

			drawTimeDisplay(window, getLocalTime());

			if (closeCount)
			{
				if (drawExit(window, closeCount))
					running = false;
			}
			else
			{
				bool isCharging = false;
				uint32_t totalCapacity = 0;
				uint32_t totalCharge = 0;
				for (uint32_t i = 0; i < batteries.length; i++)
				{
					totalCapacity += batteries.data[i].capacity;
					totalCharge += batteries.data[i].charge;
					if (batteries.data[i].isCharging)
						isCharging = true;
				}
				drawBatteryDisplay(window, totalCapacity ? (totalCharge * 10000 / totalCapacity) : -1, isCharging);
			}

			if (headphoneData.msgWindow)
			{
				if (isHeadphones(headphoneData))
					drawImage(window->frameBuf, &headphoneImg, 73, 15, 0, 0, 16, 14);
				else
					drawImage(window->frameBuf, &noheadphoneImg, 73, 15, 0, 0, 16, 14);
			}

			drawCPU(window, getCPUUsage());

			MEMORYSTATUSEX memStatus = { 0 };
			memStatus.dwLength = sizeof(memStatus);
			GlobalMemoryStatusEx(&memStatus);
			drawMem(window, memStatus.dwMemoryLoad);

			drawImage(window->frameBuf, &cpumemImg, 122, 0, 0, 0, 3, 30);

			//static size_t lastMem = 0;
			//PROCESS_MEMORY_COUNTERS pmc = { 0 };
			//GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc));
			//size_t curMem = pmc.WorkingSetSize;
			//if (curMem != lastMem)
			//	printf("mem: %+lld\n", (long long)curMem - lastMem);
			//lastMem = curMem;

			sft_window_display(window);
		}

		sft_sleep(10);
	}

	free(headphoneImg.pixels);
	free(noheadphoneImg.pixels);
	free(cpumemImg.pixels);

	uninitHeadphones(headphoneData);

	for (uint32_t i = 0; i < batteries.length; i++)
		releaseBattery(&batteries.data[i]);
	free(batteries.data);

	sft_window_close(window);

	sft_shutdown();
}