#pragma once
// Back the SH68F89 register definitions with ordinary memory for host tests.
#define SFR(name, addr) static volatile uint8_t name
#define SBIT(name, addr, bit) static volatile uint8_t name
#define __at(addr)
