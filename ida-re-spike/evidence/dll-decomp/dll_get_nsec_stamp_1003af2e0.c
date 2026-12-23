// requested: get_nsec_stamp
// resolved: get_nsec_stamp @ 1003af2e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong get_nsec_stamp(void)

{
  longlong lVar1;
  double dVar2;
  ulonglong auStackX_8 [4];
  
                    /* 0x3af2e0  722  get_nsec_stamp */
  FUN_1003aefd0();
  QueryPerformanceCounter(auStackX_8);
  dVar2 = (double)auStackX_8[0] * dRam0000000101fe6100;
  lVar1 = 0;
  if ((_UNK_10199d5e8 <= dVar2) && (dVar2 = dVar2 - _UNK_10199d5e8, dVar2 < _UNK_10199d5e8)) {
    lVar1 = -0x8000000000000000;
  }
  return (longlong)dVar2 + lVar1;
}

