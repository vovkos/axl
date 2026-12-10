//..............................................................................
//
//  This file is part of the AXL library.
//
//  AXL is distributed under the MIT license.
//  For details see accompanying license.txt file,
//  the public copy of which is also available at:
//  http://tibbo.com/downloads/archive/axl/license.txt
//
//..............................................................................

#include "pch.h"
#include "axl_io_win_UsbHub.h"
#include "axl_sys_win_CfgMgr.h"

#include <initguid.h>

DEFINE_GUID(
	GUID_DEVINTERFACE_USB_HUB,
	0xf18a0e88, 0xc30c, 0x11d0, 0x88, 0x15, 0x00, 0xa0, 0xc9, 0x06, 0xbe, 0xd8
);

namespace axl {
namespace io {
namespace win {

//..............................................................................

size_t
UsbHub::getDescriptorImpl(
	void* p, // must be big enough
	uint_t port,
	ushort_t value,
	ushort_t index,
	ushort_t length
) const {
	USB_DESCRIPTOR_REQUEST* req = (USB_DESCRIPTOR_REQUEST*)p;
	req->SetupPacket.bmRequest = 0x80;
	req->SetupPacket.bRequest = USB_REQUEST_GET_DESCRIPTOR;
	req->SetupPacket.wValue = value;
	req->SetupPacket.wIndex = index;
	req->SetupPacket.wLength = length;
	req->ConnectionIndex = port;

	dword_t offset = offsetof(USB_DESCRIPTOR_REQUEST, Data);
	dword_t size = offset + length;
	dword_t actualSize;

	bool result = ((File*)this)->ioctl(
		IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION,
		p,
		size,
		p,
		size,
		&actualSize
	);

	if (!result)
		return -1;

	if (actualSize < offset)
		return err::fail<size_t>(-1, "invalid USB_DESCRIPTOR_REQUEST");

	return actualSize;
}

bool
UsbHub::getConfigurationDescriptor(
	sl::RcArray<char>* descriptor,
	uint_t port
) const {
	char buffer[
		sizeof(USB_DESCRIPTOR_REQUEST) +
		sizeof(USB_CONFIGURATION_DESCRIPTOR)
	] = { 0 };

	size_t result = getDescriptorImpl(
		buffer,
		port,
		USB_CONFIGURATION_DESCRIPTOR_TYPE << 8,
		0,
		sizeof(USB_CONFIGURATION_DESCRIPTOR)
	);

	if (result == -1)
		return false;

	size_t offset = offsetof(USB_DESCRIPTOR_REQUEST, Data);
	USB_CONFIGURATION_DESCRIPTOR* configDesc = (USB_CONFIGURATION_DESCRIPTOR*)(((USB_DESCRIPTOR_REQUEST*)buffer)->Data);
	if (result < offset + sizeof(USB_CONFIGURATION_DESCRIPTOR) ||
		configDesc->bDescriptorType != USB_CONFIGURATION_DESCRIPTOR_TYPE ||
		configDesc->wTotalLength < sizeof(USB_CONFIGURATION_DESCRIPTOR)
	)
		return err::fail("invalid USB_CONFIGURATION_DESCRIPTOR");

	char buffer2[256];
	sl::Array<char> descriptorBuffer(mem::StorageKind_Transient, buffer2, sizeof(buffer2));

	descriptorBuffer.setCount(offset + configDesc->wTotalLength);

	result = getDescriptorImpl(
		descriptorBuffer.p(),
		port,
		USB_CONFIGURATION_DESCRIPTOR_TYPE << 8,
		0,
		configDesc->wTotalLength
	);

	if (result == -1)
		return false;

	descriptor->copy(descriptorBuffer.cp() + offset, result - offset);
	return true;
}

bool
UsbHub::getStringDescriptor(
	sl::String_w* string,
	uint_t port,
	uchar_t descriptorId,
	ushort_t languageId
) const {
	char buffer[
		sizeof(USB_DESCRIPTOR_REQUEST) +
		sizeof(USB_STRING_DESCRIPTOR) +
		MAXIMUM_USB_STRING_LENGTH
	] = { 0 };

	size_t result = getDescriptorImpl(
		buffer,
		port,
		(USB_STRING_DESCRIPTOR_TYPE << 8) | descriptorId,
		languageId,
		sizeof(USB_STRING_DESCRIPTOR)
	);

	if (result == -1)
		return false;

	size_t offset = offsetof(USB_STRING_DESCRIPTOR, bString);
	USB_STRING_DESCRIPTOR* stringDesc = (USB_STRING_DESCRIPTOR*)(((USB_DESCRIPTOR_REQUEST*)buffer)->Data);
	if (stringDesc->bDescriptorType != USB_STRING_DESCRIPTOR_TYPE ||
		stringDesc->bLength < offset
	)
		return err::fail("invalid USB_STRING_DESCRIPTOR");

	size_t length = (stringDesc->bLength - offset) / sizeof(wchar_t);
	result = getDescriptorImpl(
		buffer,
		port,
		(USB_STRING_DESCRIPTOR_TYPE << 8) | descriptorId,
		languageId,
		stringDesc->bLength
	);

	if (result == -1)
		return false;

	string->copy(stringDesc->bString, length);
	return true;
}

//..............................................................................

UsbHub*
UsbHubDb::getUsbHub(sys::win::DeviceInfo* deviceInfo) {
	uint_t parentDevInst = 0;
	bool result = sys::win::getParentDevInst(&parentDevInst, deviceInfo->getDevInfoData()->DevInst);
	if (!result)
		return NULL;

	UsbHub* hub = &m_hubMap.visit(parentDevInst)->m_value;
	if (hub->isOpen())
		return hub;

	sys::win::DeviceInfo parentDeviceInfo;
	sys::win::DeviceInfoSet deviceInfoSet;
	deviceInfoSet.attach(deviceInfo->getDevInfoSet());
	result = deviceInfoSet.findDeviceInfoByDevInst(parentDevInst, &parentDeviceInfo);
	deviceInfoSet.detach();

	if (!result)
		return err::fail<UsbHub*>(NULL, "can't find SP_DEVINFO_DATA of the device's parent");

	char buffer[256];
	sl::String_w path(mem::StorageKind_Transient, buffer, sizeof(buffer));
	SP_DEVICE_INTERFACE_DATA ifaceData = { 0 };
	ifaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

	result =
		parentDeviceInfo.enumDeviceInterfaces(GUID_DEVINTERFACE_USB_HUB, 0, &ifaceData) &&
		parentDeviceInfo.getDeviceInterfacePath(&ifaceData, &path) &&
		hub->open(path);

	return result ? hub : NULL;
}

//..............................................................................

} // namespace win
} // namespace io
} // namespace axl
