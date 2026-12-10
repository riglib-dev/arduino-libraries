// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <stdint.h>

#if defined(__AVR__)
#define IO_REG_TYPE uint8_t
#else
#define IO_REG_TYPE uint32_t
#endif
