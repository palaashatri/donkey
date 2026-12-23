// requested: is_numop1
// resolved: is_numop1 @ 10007d500


/* WARNING: Removing unreachable block (ram,0x0001000709f5) */
/* WARNING: Removing unreachable block (ram,0x000100070a20) */
/* WARNING: Removing unreachable block (ram,0x000100070a46) */
/* WARNING: Removing unreachable block (ram,0x000100070a51) */
/* WARNING: Removing unreachable block (ram,0x000100070a5c) */
/* WARNING: Removing unreachable block (ram,0x000100070a87) */
/* WARNING: Removing unreachable block (ram,0x000100070a67) */

ulonglong is_numop1(ulonglong param_1)

{
  ulonglong uVar1;
  
  if (((((param_1 & 0xf000000) == 0x2000000) || ((param_1 & 0xf000000) == 0x7000000)) ||
      (uVar1 = param_1 & 0xf000000, uVar1 == 0x6000000)) || ((param_1 & 0xf000000) == 0x1000000)) {
    uVar1 = CONCAT71((uint7)(param_1 >> 8) & 0xf0000,1);
  }
  return uVar1;
}

