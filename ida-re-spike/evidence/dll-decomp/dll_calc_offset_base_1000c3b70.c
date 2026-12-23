// requested: calc_offset_base
// resolved: calc_offset_base @ 1000c3b70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void calc_offset_base(longlong param_1,uint param_2)

{
  undefined8 uVar1;
  int iVar2;
  undefined8 uVar3;
  uint uVar4;
  undefined1 auStack_1b8 [32];
  undefined1 auStack_198 [16];
  longlong lStack_188;
  char acStack_16e [326];
  ulonglong uStack_28;
  
                    /* 0xc3b70  138  calc_offset_base */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_1b8;
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if ((-1 < (int)param_2) && ((param_2 & 0xf) != 0xf)) {
    iVar2 = 0;
    uVar3 = FUN_10006d8f0(uVar1,param_1,4);
    uVar4 = (uint)uVar3 & 0x600;
    if (uVar4 == 0x600) {
      func_0x000100048a90(auStack_198);
      decode_insn(auStack_198,param_1);
      iVar2 = -1;
      param_1 = acStack_16e[(ulonglong)(param_2 & 0xf) * 0x28] + lStack_188;
    }
    else if (uVar4 == 0x400) {
      iVar2 = FUN_10006cf10(uVar1,param_1,uVar3,0);
    }
    FUN_1000c1320(uVar1,param_1,(longlong)iVar2,0);
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_1b8);
  return;
}

