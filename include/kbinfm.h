#pragma once

#include "efi/efidef.h"

#define KERNEL_GEORGE_BOOLE_AAAA { 0x0000, 0x0000, 0x0001 }
#define MAX_BINARY_CODE_SIZE 0x200000

#pragma pack(push, 1)
/// @brief Format of kernel binary file
typedef struct {
	UINT16 Version[3];
	UINT64 BinarySize;
	UINT8 BinaryCode[MAX_BINARY_CODE_SIZE];
} KERNEL_BINARY;

typedef struct {
	UINT64 FoundHandleIndex;
	UINT64 FoundFileSize;
	EFI_LBA StartSectorAddress;
} FOUND_KERNEL_INFO;
#pragma pack(pop)
