// requested: swap64
// resolved: swap64 @ 1003b3bd0


undefined8 swap64(undefined8 param_1)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = (uint)param_1;
                    /* 0x3b3bd0  1755  swap64 */
  uVar1 = (uint)((ulonglong)param_1 >> 0x20);
  return CONCAT44(uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18,
                  uVar1 >> 0x18 | (uVar1 & 0xff0000) >> 8 | (uVar1 & 0xff00) << 8 | uVar1 << 0x18);
}

