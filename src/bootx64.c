#include "efi/eficio.h"
#include "efi/efimem.h"
#include "efi/efiutils.h"
#include "kbinfm.h"
#include "snailfs.h"

#define KERNEL_VIRTUAL_BASE 0x0000000010001000
#define SYSTEM_CHECK_LOCATION { L"efi", L"afwjos", L"scheck.efi" }

typedef struct {
	EFI_MEMORY_DESCRIPTOR* MemoryMap;
	UINTN MemoryMapSize;
	UINTN DescriptorSize;
	UINT64 KernelPhysicalAddress;
	UINT64 KernelVirtualAddress;
	UINTN KernelPageCount;
} BOOT_INFO;

EFI_HANDLE SystemCheckImage = NULL;

VOID UefiInitializeImage(IN EFI_HANDLE ImageHandle) {
	EFI_STATUS Status;
	UefiMemInit();
	Status = gBS->LocateProtocol(&gDevicePathToTextProtocolGuid, NULL, (VOID**)&gDevicePathToTextProtocol);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"LocateProtocol >> Lc4bMjr5gxaW << [bootx64::UefiInitializeImage]");
	Status = gBS->LocateProtocol(&gDevicePathFromTextProtocolGuid, NULL, (VOID**)&gDevicePathFromTextProtocol);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"LocateProtocol >> KMgqBBRJYLFN << [bootx64::UefiInitializeImage]");
	Status = gBS->LocateProtocol(&gDevicePathUtilitiesProtocolGuid, NULL, (VOID**)&gDevicePathUtilitiesProtocol);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"LocateProtocol >> omELRBEyMb4a << [bootx64::UefiInitializeImage]");
	Status = gBS->HandleProtocol(ImageHandle, &gLoadedImageProtocolGuid, (VOID**)&gLoadedImageProtocol);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"HandleProtocol >> FYJYiyWsbSbM << [bootx64::UefiInitializeImage]");
}

VOID UefiLoadSystemCheck(IN EFI_HANDLE ImageHandle) {
	EFI_STATUS Status;
	CHAR16* SystemCheckLocation[3] = SYSTEM_CHECK_LOCATION;
	EFI_DEVICE_PATH_PROTOCOL* SystemCheckNodes[3];
	EFI_DEVICE_PATH_PROTOCOL* SystemCheckPath;
	for (UINTN i = 0; i < 3; i++) SystemCheckNodes[i] = gDevicePathFromTextProtocol->ConvertTextToDeviceNode(SystemCheckLocation[i]);
	Status = gBS->OpenProtocol(
		gLoadedImageProtocol->DeviceHandle, &gDevicePathProtocolGuid, (VOID**)&SystemCheckPath,
		ImageHandle, NULL, EFI_OPEN_PROTOCOL_GET_PROTOCOL);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"OpenProtocol >> 5roQjGJTiHQM << [bootx64::UefiLoadSystemCheck]");
	gST->ConOut->OutputString(gST->ConOut, L"\r\nDEVP: ");
	gST->ConOut->OutputString(
		gST->ConOut, gDevicePathToTextProtocol->ConvertDevicePathToText(
			SystemCheckPath, FALSE, FALSE));
	gST->ConOut->OutputString(gST->ConOut, L"\r\nFinding system check application... ");
	for (UINTN i = 0; i < 3; i++) SystemCheckPath = gDevicePathUtilitiesProtocol->AppendDeviceNode(SystemCheckPath, SystemCheckNodes[i]);
	Status = gBS->LoadImage(FALSE, ImageHandle, SystemCheckPath, NULL, 0, &SystemCheckImage);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"LoadImage >> sa5Q2t/ritW7 << [bootx64::UefiLoadSystemCheck]");
}

EFI_STATUS UefiMain(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable) {
	EFI_STATUS Status;
	EFI_INPUT_KEY ShutdownKey;
	UINTN CurrentMapSize;
	UINTN HandleCount;
	UINTN KernelPageCount;
	UINTN ExitDataSize = 0;
	UINT64 OldCr3 = 0;
	EFI_PHYSICAL_ADDRESS KernelPhysicalAddress = 0;
	BOOT_INFO BootInfo;
	CHAR16* ExitData = NULL;
	EFI_HANDLE* BlockControllerHandles = NULL;
	FOUND_KERNEL_INFO* KernelInfo;
	UINT8* GptHeaderBuffer = NULL;
	EFI_PARTITION_TABLE_HEADER* GptHeader;
	UINT8* PartitionEntryBuffer = NULL;
	EFI_PARTITION_ENTRY* PartitionEntry;
	UINT8* TableHdrBuffer;
	SNAILFS_FILE* KernelFile = NULL;
	KERNEL_BINARY* KernelBinary = NULL;
	UINT64* OldPml4 = NULL;
	UINT64* NewPml4 = NULL;
	VOID (*KernelEntry)(BOOT_INFO*);
	gST = SystemTable;
	gBS = SystemTable->BootServices;
	gRT = SystemTable->RuntimeServices;
	Status = gBS->SetWatchdogTimer(0, 0, 0, NULL);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"SetWatchdogTimer >> LVRgc+p7CSoc << [bootx64::UefiMain]");
	UefiInitializeConsole();
	gST->ConOut->OutputString(gST->ConOut, L"Hello, world! This is Achatina Fulica White Jade.\r\n");
	gST->ConOut->OutputString(gST->ConOut, L"Initialized console and services.\r\n");
	UefiInitializeImage(ImageHandle);
	gST->ConOut->OutputString(gST->ConOut, L"Initialized image and device path.\r\nVENDOR: ");
	gST->ConOut->OutputString(gST->ConOut, gST->FirmwareVendor);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nBASE: ");
	UefiPrintMemoryAddress((UINTN)gLoadedImageProtocol->ImageBase);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nSIZE: ");
	UefiPrintDecimalUnsigned(gLoadedImageProtocol->ImageSize);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nPATH: ");
	gST->ConOut->OutputString(
		gST->ConOut, gDevicePathToTextProtocol->ConvertDevicePathToText(
			gLoadedImageProtocol->FilePath, FALSE, FALSE));
	UefiLoadSystemCheck(ImageHandle);
	gST->ConOut->OutputString(gST->ConOut, L"PROFIT!\r\nRunning system check application...\r\n");
	Status = gBS->StartImage(SystemCheckImage, &ExitDataSize, &ExitData);
	if (Status != UD_EFI_FOUND) UefiErrorShutdown(Status, L"StartImage >> IBFivywzWeBZ << [bootx64::UefiMain]");
	KernelInfo = (FOUND_KERNEL_INFO*)ExitData;
	gST->ConOut->OutputString(gST->ConOut, L"EXIT DATA SIZE: ");
	UefiPrintDecimalUnsigned(ExitDataSize);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nFOUND HANDLE INDEX: ");
	UefiPrintDecimalUnsigned(KernelInfo->FoundHandleIndex);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nFOUND FILE SIZE: ");
	UefiPrintDecimalUnsigned(KernelInfo->FoundFileSize);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nSTART SECTOR ADDRESS: ");
	UefiPrintDecimalUnsigned(KernelInfo->StartSectorAddress);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nVerifying kernel information...\r\n");
	Status = gBS->LocateHandleBuffer(ByProtocol, &gBlockIoProtocolGuid, NULL, &HandleCount, &BlockControllerHandles);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"LocateHandleBuffer >> KOglKHh13wzf << [bootx64::UefiMain]");
	if (KernelInfo->FoundHandleIndex >= HandleCount) {
		gST->ConOut->OutputString(gST->ConOut, L"Handle index which can find kernel binary is wrong!\r\n");
		UefiErrorShutdown(EFI_NOT_FOUND, L"if >> 0yeYNwaiUTEG << [bootx64::UefiMain]");
	}
	Status = gBS->HandleProtocol(BlockControllerHandles[KernelInfo->FoundHandleIndex], &gBlockIoProtocolGuid, (VOID**)&gBlockIoProtocol);
	if (Status != EFI_SUCCESS) UefiErrorShutdown(Status, L"HandleProtocol >> tTmELBt5ii1W << [bootx64::UefiMain]");
	if (gBlockIoProtocol->Media->LogicalPartition) {
		gST->ConOut->OutputString(gST->ConOut, L"Handle index must indicate physical disk!\r\n");
		UefiErrorShutdown(EFI_NOT_FOUND, L"if >> HWxOnP5I4Rki << [bootx64::UefiMain]");
	}
	GptHeaderBuffer = (UINT8*)UefiMalloc(gBlockIoProtocol->Media->BlockSize);
	Status = gBlockIoProtocol->ReadBlocks(
		gBlockIoProtocol, gBlockIoProtocol->Media->MediaId, (EFI_LBA)1,
		gBlockIoProtocol->Media->BlockSize, GptHeaderBuffer);
	if (Status != EFI_SUCCESS) {
		UefiFree(GptHeaderBuffer);
		UefiErrorShutdown(Status, L"ReadBlocks >> 9GBBBjDcdNAk << [bootx64::UefiMain]");
	}
	GptHeader = (EFI_PARTITION_TABLE_HEADER*)GptHeaderBuffer;
	if (GptHeader->Hdr.Signature != EFI_PTAB_HEADER_ID) {
		gST->ConOut->OutputString(gST->ConOut, L"Handle index indicates wrong disk!\r\n");
		UefiErrorShutdown(EFI_NOT_FOUND, L"if >> KTuwPp46YRTO << [bootx64::UefiMain]");
	}
	PartitionEntryBuffer = (UINT8*)UefiMalloc(gBlockIoProtocol->Media->BlockSize);
	Status = gBlockIoProtocol->ReadBlocks(
		gBlockIoProtocol, gBlockIoProtocol->Media->MediaId, (EFI_LBA)2,
		gBlockIoProtocol->Media->BlockSize, PartitionEntryBuffer);
	if (Status != EFI_SUCCESS) {
		UefiFree(GptHeaderBuffer);
		UefiFree(PartitionEntryBuffer);
		UefiErrorShutdown(Status, L"ReadBlocks >> riHyVKPmQTQm << [bootx64::UefiMain]");
	}
	PartitionEntry = (EFI_PARTITION_ENTRY*)PartitionEntryBuffer;
	if (IsZeroGUID(PartitionEntry[1].PartitionTypeGUID)) {
		gST->ConOut->OutputString(gST->ConOut, L"Unable to find OS partition!\r\n");
		UefiFree(GptHeaderBuffer);
		UefiFree(PartitionEntryBuffer);
		UefiErrorShutdown(EFI_NOT_FOUND, L"IsZeroGUID >> vEFmDMkCqT6+ << [bootx64::UefiMain]");
	}
	UefiMemCpy(gOperatingSystemEntry, &PartitionEntry[1], sizeof(EFI_PARTITION_ENTRY));
	gOperatingSystemBlockIo = gBlockIoProtocol;
	UefiFree(GptHeaderBuffer);
	UefiFree(PartitionEntryBuffer);
	TableHdrBuffer = (UINT8*)UefiMalloc(gOperatingSystemBlockIo->Media->BlockSize);
	Status = gOperatingSystemBlockIo->ReadBlocks(
		gOperatingSystemBlockIo,
		gOperatingSystemBlockIo->Media->MediaId,
		gOperatingSystemEntry->StartingLBA + 1,
		gOperatingSystemBlockIo->Media->BlockSize,
		TableHdrBuffer);
	if (Status != EFI_SUCCESS) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiErrorShutdown(Status, L"ReadBlocks >> Scqub5toRzhT << [bootx64::UefiMain]");
	}
	UefiCheckSnailTableHdr((SNAILFS_TABLE_HEADER*)TableHdrBuffer, &Status);
	if (Status != EFI_SUCCESS) {
		gST->ConOut->OutputString(gST->ConOut, L"Handle index indicates wrong partition!\r\n");
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiErrorShutdown(Status, L"UefiCheckSnailTableHdr >> gcQlgVveUizi << [bootx64::UefiMain]");
	}
	gTableHdr = (SNAILFS_TABLE_HEADER*)TableHdrBuffer;
	gST->ConOut->OutputString(gST->ConOut, L"Opening kernel binary file...\r\n");
	KernelFile = UefiSnailFileOpen(L"/kernel.bin", 'r', &Status);
	if (Status != EFI_SUCCESS) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiErrorShutdown(Status, L"UefiSnailFileOpen >> lY6M80eh65+d << [bootx64::UefiMain]");
	}
	if (KernelFile->FileSize != KernelInfo->FoundFileSize) {
		gST->ConOut->OutputString(gST->ConOut, L"Kernel information indicates wrong file!\r\n");
		UefiSnailFileClose(KernelFile);
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiErrorShutdown(EFI_NOT_FOUND, L"if >> pt7cSEzXgKc4 << [bootx64::UefiMain]");
	}
	KernelBinary = (KERNEL_BINARY*)UefiMalloc(sizeof(KERNEL_BINARY));
	UefiSnailFileRead(KernelBinary, KernelFile->FileSize, KernelFile);
	UefiSnailFileClose(KernelFile);
	gST->ConOut->OutputString(gST->ConOut, L"\r\nChecking kernel binary file...\r\n");
	if (IsZeroSpace(KernelBinary->Version, sizeof(KernelBinary->Version))) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiFree(KernelBinary);
		gST->ConOut->OutputString(gST->ConOut, L"FAILED: Kernel binary file is corrupted!\r\n");
		UefiErrorShutdown(EFI_NOT_FOUND, L"IsZeroSpace >> oFGs2zDOwEu9 << [bootx64::UefiMain]");
	}
	gST->ConOut->OutputString(gST->ConOut, L"PROFIT: Completed to verify kernel information!\r\n");
	KernelPageCount = (KernelBinary->BinarySize + 0x0FFF) / 0x1000;
	Status = gBS->AllocatePages(AllocateAnyPages, EfiLoaderData, KernelPageCount, &KernelPhysicalAddress);
	if (Status != EFI_SUCCESS) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiFree(KernelBinary);
		UefiErrorShutdown(Status, L"AllocatePages >> CRf9bAk5kAri << [bootx64::UefiMain]");
	}
	gST->ConOut->OutputString(gST->ConOut, L"Loading kernel binary code into page...\r\n");
	UefiMemCpy((VOID*)KernelPhysicalAddress, KernelBinary->BinaryCode, KernelBinary->BinarySize);
	gST->ConOut->OutputString(gST->ConOut, L"Setting up PML4 table...\r\n");
	__asm__ volatile ("mov %%cr3, %0" : "=r"(OldCr3));
	OldPml4 = (UINT64*)(OldCr3 & PAGE_ADDR_MASK);
	NewPml4 = UefiPageTableInit();
	if (NewPml4 == NULL) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiFree(KernelBinary);
		UefiErrorShutdown(EFI_OUT_OF_RESOURCES, L"UefiPageTableInit >> HhKwoYEpH7mC << [bootx64::UefiMain]");
	}
	UefiMemCpy(NewPml4, OldPml4, 0x1000);
	for (UINTN i = 0; i < KernelPageCount; i++) {
		Status = UefiMapPage(NewPml4, KERNEL_VIRTUAL_BASE + i * 0x1000, KernelPhysicalAddress + i * 0x1000);
		if (Status != EFI_SUCCESS) {
			UefiFree(gOperatingSystemEntry);
			UefiFree(TableHdrBuffer);
			UefiFree(KernelBinary);
			UefiErrorShutdown(Status, L"UefiMapPage >> gZoDBS3dhOL2 << [bootx64::UefiMain]");
		}
	}
	gST->ConOut->OutputString(gST->ConOut, L"Loading memory descriptor...\r\n");
	Status = UefiMemMapInit();
	if (Status != EFI_SUCCESS && Status != EFI_BUFFER_TOO_SMALL) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiFree(KernelBinary);
		UefiErrorShutdown(Status, L"UefiMemMapInit >> zBTZlBwlPUWW << [bootx64::UefiMain]");
	}
	MemoryMapData.MemoryMapSize += MemoryMapData.DescriptorSize * 2;
	Status = gBS->AllocatePool(EfiLoaderData, MemoryMapData.MemoryMapSize, (VOID**)&MemoryMapData.MemoryMap);
	if (Status != EFI_SUCCESS) {
		UefiFree(gOperatingSystemEntry);
		UefiFree(TableHdrBuffer);
		UefiFree(KernelBinary);
		UefiErrorShutdown(Status, L"AllocatePool >> 8+yGdCxqF11w << [bootx64::UefiMain]");
	}
	while (TRUE) {
		CurrentMapSize = MemoryMapData.MemoryMapSize;
		Status = gBS->GetMemoryMap(
			&CurrentMapSize, MemoryMapData.MemoryMap, &MemoryMapData.MapKey,
			&MemoryMapData.DescriptorSize, &MemoryMapData.DescriptorVersion);
		if (Status != EFI_SUCCESS) {
			UefiFree(gOperatingSystemEntry);
			UefiFree(TableHdrBuffer);
			UefiFree(KernelBinary);
			UefiErrorShutdown(Status, L"AllocatePool >> Xe+wlgrpzLPl << [bootx64::UefiMain]");
		}
		Status = gBS->ExitBootServices(ImageHandle, MemoryMapData.MapKey);
		if (Status == EFI_SUCCESS) {
			MemoryMapData.MemoryMapSize = CurrentMapSize;
			break;
		}
	}
	__asm__ volatile ("cli");
	__asm__ volatile ("mov %0, %%cr3" : : "r"((UINT64)NewPml4) : "memory");
	BootInfo.MemoryMap = MemoryMapData.MemoryMap;
	BootInfo.MemoryMapSize = MemoryMapData.MemoryMapSize;
	BootInfo.DescriptorSize = MemoryMapData.DescriptorSize;
	BootInfo.KernelPhysicalAddress = KernelPhysicalAddress;
	BootInfo.KernelVirtualAddress = KERNEL_VIRTUAL_BASE;
	BootInfo.KernelPageCount = KernelPageCount;
	KernelEntry = (VOID (*)(BOOT_INFO*))KERNEL_VIRTUAL_BASE;
	KernelEntry(&BootInfo);
	gST->ConOut->OutputString(gST->ConOut, L"Press keyboard to shutdown.\r\n");
	do {
		Status = gST->ConIn->ReadKeyStroke(gST->ConIn, &ShutdownKey);
	} while (Status == EFI_NOT_READY);
	gST->ConOut->OutputString(gST->ConOut, L"Un escargot au lieu d\'une petite amie.\r\n");
	gRT->ResetSystem(EfiResetShutdown, EFI_SUCCESS, 0, NULL);
	return EFI_SUCCESS;
}
