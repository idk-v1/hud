#pragma once

#define WIN32_LEAN_AND_MEAN
#define NO_STRICT
#define NOMINMAX
#include <Windows.h>
#include <ioapiset.h>
#include <winioctl.h>
#include <Poclass.h>
#include <setupapi.h>
#include <Devguid.h>
// SetupAPI.lib;

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>


#define ARRAY(type) typedef struct {type* data; uint64_t length; } type##_array;

#define MODINC(var, mod) (var) = ((var) + 1) % (mod)
#define MODDEC(var, mod) (var) = ((var) + (mod) - 1) % (mod)

typedef struct BatteryInfo
{
	HANDLE handle;
	uint32_t tag;

	uint32_t wear;
	uint32_t capacity;
	uint32_t charge;
	uint8_t isCharging;
} BatteryInfo;

ARRAY(BatteryInfo);


static void winErr(const char* label)
{
	DWORD err = GetLastError();
	if (err)
	{
		char* buf = NULL;
		FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
			NULL, err, 0, &buf, 0, NULL);

		printf("\"%s\" ERROR:(%u) %s\n", label, err, buf);

		LocalFree(buf);
	}
}

static HANDLE openDevice(const char* name)
{
	return CreateFileA(name,
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE,
		NULL, OPEN_EXISTING, 0, NULL);
}


static uint32_t getBatteryTag(HANDLE hDev)
{
	uint32_t wait = 0;
	uint32_t tag = 0;
	uint32_t numBytes = 0;

	DeviceIoControl(hDev, IOCTL_BATTERY_QUERY_TAG,
		&wait, sizeof(wait),
		&tag, sizeof(tag),
		&numBytes, NULL);

	return tag;
}

static BATTERY_INFORMATION getBatteryInfo(HANDLE hDev, uint32_t tag)
{

	BATTERY_QUERY_INFORMATION batteryQInfo = { 0 };
	batteryQInfo.InformationLevel = BatteryInformation;
	batteryQInfo.BatteryTag = tag;

	BATTERY_INFORMATION batteryInfo = { 0 };

	uint32_t numBytes = 0;
	BOOL foundDev = DeviceIoControl(hDev, IOCTL_BATTERY_QUERY_INFORMATION,
		&batteryQInfo, sizeof(batteryQInfo),
		&batteryInfo, sizeof(batteryInfo),
		&numBytes, NULL);

	return batteryInfo;
}

static BATTERY_STATUS getBatteryStatus(HANDLE hDev, uint32_t tag)
{
	BATTERY_WAIT_STATUS wait = { 0 };
	wait.BatteryTag = tag;

	BATTERY_STATUS batteryStatus = { 0 };

	uint32_t numBytes = 0;
	BOOL foundDev = DeviceIoControl(hDev, IOCTL_BATTERY_QUERY_STATUS,
		&wait, sizeof(wait),
		&batteryStatus, sizeof(batteryStatus),
		&numBytes, NULL);

	return batteryStatus;
}


static BatteryInfo initBattery(const char* name)
{
	BatteryInfo battery = { 0 };
	battery.handle = openDevice(name);

	battery.tag = getBatteryTag(battery.handle);

	BATTERY_INFORMATION batteryInfo = getBatteryInfo(
		battery.handle, battery.tag);
	battery.capacity = batteryInfo.FullChargedCapacity;

	battery.wear = batteryInfo.DesignedCapacity;
	battery.wear -= battery.capacity;

	BATTERY_STATUS batteryStatus = getBatteryStatus(
		battery.handle, battery.tag);
	battery.charge = batteryStatus.Capacity;
	battery.isCharging = (batteryStatus.PowerState & BATTERY_POWER_ON_LINE) != 0;

	return battery;
}


static void releaseBattery(BatteryInfo* battery)
{
	CloseHandle(battery->handle);
	memset(battery, 0, sizeof(*battery));
}


static uint32_t getBatteryCount()
{
	HDEVINFO devInfo = SetupDiGetClassDevsA(&GUID_DEVCLASS_BATTERY,
		NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);

	uint32_t i = 0;
	for (; ; i++)
	{
		SP_DEVICE_INTERFACE_DATA did = { 0 };
		did.cbSize = sizeof(did);

		if (SetupDiEnumDeviceInterfaces(devInfo, NULL,
			&GUID_DEVCLASS_BATTERY, i, &did))
		{
			uint32_t devInfoSize = 0;
			SetupDiGetDeviceInterfaceDetailA(devInfo, &did, NULL, NULL,
				&devInfoSize, NULL);

			if (GetLastError() == ERROR_NO_MORE_ITEMS)
				break;
		}
		else
			break;
	}

	SetupDiDestroyDeviceInfoList(devInfo);

	return i;
}

static BatteryInfo_array getBatteries()
{
	BatteryInfo_array batteries = { 0 };
	batteries.length = getBatteryCount();
	batteries.data = malloc(sizeof(*batteries.data) * batteries.length);

	HDEVINFO devInfo = SetupDiGetClassDevsA(&GUID_DEVCLASS_BATTERY,
		NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);

	for (uint32_t i = 0; batteries.length; i++)
	{
		SP_DEVICE_INTERFACE_DATA did = { 0 };
		did.cbSize = sizeof(did);

		if (SetupDiEnumDeviceInterfaces(devInfo, NULL,
			&GUID_DEVCLASS_BATTERY, i, &did))
		{
			uint32_t devInfoSize = 0;
			SetupDiGetDeviceInterfaceDetailA(devInfo, &did, NULL, NULL,
				&devInfoSize, NULL);

			SP_INTERFACE_DEVICE_DETAIL_DATA_A* iddd = malloc(devInfoSize);
			if (iddd)
			{
				iddd->cbSize = sizeof(*iddd);
				SetupDiGetDeviceInterfaceDetailA(devInfo, &did, iddd,
					devInfoSize, &devInfoSize, NULL);

				batteries.data[i] = initBattery(iddd->DevicePath);

				free(iddd);
			}
		}
		else
			break;
	}

	SetupDiDestroyDeviceInfoList(devInfo);

	return batteries;
}


static bool updateBatteries(BatteryInfo_array* batteries)
{
	bool change = false;

	for (uint32_t i = 0; i < batteries->length; i++)
	{
		uint32_t tag = getBatteryTag(batteries->data[i].handle);
		if (batteries->data[i].tag != tag)
			change = true;
		batteries->data[i].tag = tag;

		BATTERY_INFORMATION batteryInfo = getBatteryInfo(
			batteries->data[i].handle, batteries->data[i].tag);
		BATTERY_STATUS batteryStatus = getBatteryStatus(
			batteries->data[i].handle, batteries->data[i].tag);

		bool isCharging = (batteryStatus.PowerState & BATTERY_POWER_ON_LINE) != 0;

		if (batteries->data[i].charge != batteryStatus.Capacity ||
			batteries->data[i].isCharging != isCharging)
			change = true;

		batteries->data[i].isCharging = isCharging;
		batteries->data[i].charge = batteryStatus.Capacity;

		batteries->data[i].capacity = batteryInfo.FullChargedCapacity;

		batteries->data[i].wear = batteryInfo.DesignedCapacity;
		batteries->data[i].wear -= batteries->data[i].capacity;
	}

	return change;
}
