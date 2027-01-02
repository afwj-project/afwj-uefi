#include "efi/efimem.h"

EFI_MEMORY_TUPLE PoolTable[2048];
EFI_MEMORY_MAP MemoryMapData;

VOID UefiMemInit() {
	for (UINTN i = 0; i < 2048; i++) {
		PoolTable[i].Size = 0;
		PoolTable[i].Ptr = NULL;
	}
}

/// @brief Memory allocation for UEFI
/// @param Size Memory size
/// @return Memory address
VOID* UefiMalloc(IN UINTN Size) {
	VOID* Pool;
	EFI_STATUS Status = gBS->AllocatePool(EfiLoaderData, Size, &Pool);
	if (Status != EFI_SUCCESS) Pool = NULL;
	for (UINTN i = 0; i < 2048; i++) {
		if (PoolTable[i].Ptr == NULL && PoolTable[i].Size == 0) {
			PoolTable[i].Size = Size;
			PoolTable[i].Ptr = Pool;
			break;
		}
	}
	return Pool;
}

/// @brief Memory re-allocation for UEFI
/// @param Pool Old memory address
/// @param Size New memory size
/// @return New memory address
EFI_STATUS UefiRealloc(IN OUT VOID** Pool, IN UINTN Size) {
	VOID* Temp = *Pool;
	EFI_STATUS Status = gBS->AllocatePool(EfiLoaderData, Size, Pool);
	if (Status != EFI_SUCCESS) return Status;
	UINT64 TempSize = UefiGetMemSize(Temp, &Status);
	if (Status != EFI_SUCCESS) return Status;
	gBS->CopyMem(*Pool, Temp, TempSize);
	for (UINTN i = 0; i < 2048; i++) {
		if (PoolTable[i].Ptr == Temp && PoolTable[i].Size == TempSize) {
			PoolTable[i].Size = Size;
			PoolTable[i].Ptr = *Pool;
			break;
		}
	}
	return EFI_SUCCESS;
}

UINT64 UefiGetMemSize(IN VOID* Pool, OUT EFI_STATUS* StatusRef) {
	for (UINTN i = 0; i < 2048; i++) {
		if (PoolTable[i].Ptr == Pool) {
			*StatusRef = EFI_SUCCESS;
			return PoolTable[i].Size;
		}
	}
	*StatusRef = EFI_NOT_FOUND;
	return 0;
}

/// @brief Memory free for UEFI
/// @param Pool Memory address
/// @return Nothing
VOID UefiFree(IN VOID* Pool) {
	for (UINTN i = 0; i < 2048; i++) {
		if (PoolTable[i].Ptr == Pool) {
			PoolTable[i].Size = 0;
			PoolTable[i].Ptr = NULL;
			break;
		}
	}
	gBS->FreePool(Pool);
}

EFI_STATUS UefiMemMapInit() {
	EFI_STATUS Status;
	MemoryMapData.MemoryMapSize = 0;
	MemoryMapData.MemoryMap = NULL;
	MemoryMapData.MapKey = 0;
	MemoryMapData.DescriptorSize = 0;
	MemoryMapData.DescriptorVersion = 0;
	Status = gBS->GetMemoryMap(
		&MemoryMapData.MemoryMapSize,
		MemoryMapData.MemoryMap,
		&MemoryMapData.MapKey,
		&MemoryMapData.DescriptorSize,
		&MemoryMapData.DescriptorVersion
	);
	return Status;
}

UINT64* UefiPageTableInit() {
	EFI_STATUS Status;
	EFI_PHYSICAL_ADDRESS Address = 0;
	Status = gBS->AllocatePages(AllocateAnyPages, EfiLoaderData, 1, &Address);
	if (Status != EFI_SUCCESS) return NULL;
	UefiMemSet((VOID*)Address, 0x1000, 0x00);
	return (UINT64*)Address;
}

UINT64* UefiPageTableSearch(IN UINT64* PageTable, IN UINT64 Index) {
	if (PageTable[Index] & PAGE_BIT_P) return (UINT64*)(PageTable[Index] & PAGE_ADDR_MASK);
	UINT64* NewPageTable = UefiPageTableInit();
	if (NewPageTable == NULL) return NULL;
	PageTable[Index] = ((UINT64)NewPageTable & PAGE_ADDR_MASK) | PAGE_BIT_P | PAGE_BIT_W;
	return NewPageTable;
}

EFI_STATUS UefiMapPage(
	IN UINT64* PageMapLevel4,
	IN EFI_VIRTUAL_ADDRESS VirtualAddress,
	IN EFI_PHYSICAL_ADDRESS PhysicalAddress
) {
	UINTN Pml4Index = (VirtualAddress >> 39) & 0x1FF;
	UINTN PdpIndex = (VirtualAddress >> 30) & 0x1FF;
	UINTN PdIndex = (VirtualAddress >> 21) & 0x1FF;
	UINTN PtIndex = (VirtualAddress >> 12) & 0x1FF;
	UINT64* Pdp = UefiPageTableSearch(PageMapLevel4, Pml4Index);
	if (Pdp == NULL) return EFI_OUT_OF_RESOURCES;
	UINT64* Pd = UefiPageTableSearch(Pdp, PdpIndex);
	if (Pd == NULL) return EFI_OUT_OF_RESOURCES;
	UINT64* Pt = UefiPageTableSearch(Pd, PdIndex);
	if (Pt == NULL) return EFI_OUT_OF_RESOURCES;
	Pt[PtIndex] = (PhysicalAddress & PAGE_ADDR_MASK) | PAGE_BIT_P | PAGE_BIT_W;
	return EFI_SUCCESS;
}
