// requested: 0x1400218f0
// resolved: FUN_1400218f0 @ 1400218f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1400218f0(undefined8 param_1,undefined2 param_2)

{
  undefined1 auStack_278 [32];
  undefined1 auStack_258 [576];
  ulonglong uStack_18;
  
  uStack_18 = _DAT_14006e100 ^ (ulonglong)auStack_278;
  FUN_140023bc0(auStack_258,param_1,param_2);
  FUN_140035780(auStack_258);
  FUN_1400247a0(auStack_258);
  FUN_140048360(uStack_18 ^ (ulonglong)auStack_278);
  return;
}

