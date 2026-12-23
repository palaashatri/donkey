// requested: del_named_type
// resolved: del_named_type @ 100284e20


ulonglong del_named_type(longlong param_1,longlong param_2,uint param_3)

{
  undefined8 *puVar1;
  byte bVar2;
  undefined4 uVar3;
  undefined4 auStackX_8 [2];
  
                    /* 0x284e20  293  del_named_type */
  puVar1 = *(undefined8 **)(uRam0000000101fddb40 + 0x668);
  if (param_2 == 0) {
    return uRam0000000101fddb40 & 0xffffffffffffff00;
  }
  if (param_1 == 0) {
    param_1 = puVar1[1];
  }
  auStackX_8[0] = 0;
  if ((param_3 & 1) == 0) {
    bVar2 = FUN_100280a90(puVar1,param_1,param_2,0);
    uVar3 = 0;
    if (bVar2 != 0) goto code_r0x000100284eac;
  }
  bVar2 = FUN_100274de0(puVar1,param_1,param_2,param_3 & 0xfffffffb,auStackX_8);
  uVar3 = auStackX_8[0];
code_r0x000100284eac:
  if (bVar2 != 0) {
    *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
    FUN_10027d730(*puVar1,2,0,uVar3,param_2);
  }
  return (ulonglong)bVar2;
}

