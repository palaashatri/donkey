// requested: is_numop0
// resolved: is_numop0 @ 10007d4e0


/* WARNING: Removing unreachable block (ram,0x0001000709f5) */
/* WARNING: Removing unreachable block (ram,0x000100070a20) */
/* WARNING: Removing unreachable block (ram,0x000100070a46) */
/* WARNING: Removing unreachable block (ram,0x000100070a51) */
/* WARNING: Removing unreachable block (ram,0x000100070a5c) */
/* WARNING: Removing unreachable block (ram,0x000100070a87) */
/* WARNING: Removing unreachable block (ram,0x000100070a67) */

ulonglong is_numop0(ulonglong param_1)

{
  ulonglong uVar1;
  
  if (((((param_1 & 0xf00000) == 0x200000) || ((param_1 & 0xf00000) == 0x700000)) ||
      (uVar1 = param_1 & 0xf00000, uVar1 == 0x600000)) || ((param_1 & 0xf00000) == 0x100000)) {
    uVar1 = CONCAT71((uint7)(param_1 >> 8) & 0xf000,1);
  }
  return uVar1;
}

