#pragma once

#include "efigvars.h"

#define UefiMemCpy gBS->CopyMem ///< Memory Copy Function
#define UefiMemSet gBS->SetMem ///< Memory Set Function

#define PAGE_BIT_P (1 << 0)
#define PAGE_BIT_W (1 << 1)
#define PAGE_BIT_U (1 << 2)
#define PAGE_BIT_A (1 << 5)
#define PAGE_BIT_D (1 << 6)
#define PAGE_BIT_N (1 << 63)
#define PAGE_ADDR_MASK 0x000FFFFFFFFFF000

typedef struct {
	UINT64 Size;
	VOID* Ptr;
} EFI_MEMORY_TUPLE;

typedef struct {
	UINTN MemoryMapSize;
	EFI_MEMORY_DESCRIPTOR* MemoryMap;
	UINTN MapKey;
	UINTN DescriptorSize;
	UINT32 DescriptorVersion;
} EFI_MEMORY_MAP;

extern EFI_MEMORY_MAP MemoryMapData;
extern UINT64 NextAllocPage;

VOID UefiMemInit();
VOID* UefiMalloc(IN UINTN Size);
EFI_STATUS UefiRealloc(IN OUT VOID** Pool, IN UINTN Size);
UINT64 UefiGetMemSize(IN VOID* Pool, OUT EFI_STATUS* StatusRef);
VOID UefiFree(IN VOID* Pool);
EFI_STATUS UefiMemMapInit();
UINT64* UefiPageTableInit();
UINT64* UefiPageTableSearch(IN UINT64* PageTable, IN UINT64 Index);
EFI_STATUS UefiMapPage(
	IN UINT64* PageMapLevel4,
	IN EFI_VIRTUAL_ADDRESS VirtualAddress,
	IN EFI_PHYSICAL_ADDRESS PhysicalAddress
);
