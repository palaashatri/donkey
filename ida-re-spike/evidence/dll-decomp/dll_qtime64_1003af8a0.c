// requested: qtime64
// resolved: qtime64 @ 1003af8a0


ulonglong qtime64(void)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ulonglong auStackX_8 [4];
  
                    /* 0x3af8a0  1452  qtime64 */
  GetSystemTimeAsFileTime(auStackX_8);
  uVar2 = auStackX_8[0] / 10 + 0xffd6a169b779c000;
  uVar1 = uVar2 / 1000000;
  return (longlong)((int)uVar2 + (int)uVar1 * -1000000) | uVar1 << 0x20;
}

