// requested: is_align_insn
// resolved: is_align_insn @ 1000f1bb0


ulonglong is_align_insn(undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  int iVar1;
  uint uVar2;
  ulonglong uVar3;
  undefined8 uStackX_10;
  undefined8 uStackX_18;
  undefined8 uStackX_20;
  
                    /* 0xf1bb0  975  is_align_insn */
  iVar1 = *(int *)(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0) + 0x70);
  if (iVar1 != 0) {
    uVar2 = get_aflags();
    if ((uVar2 >> 0x1c & 1) != 0) {
      uStackX_10 = (ulonglong)uStackX_10._4_4_ << 0x20;
      FUN_1000eae10(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0) + 0x70,
                    &uStackX_10,0x76);
      uVar3 = FUN_10004bce0(0x2b,param_1);
      uStackX_10 = CONCAT44(uStackX_10._4_4_,iVar1);
      FUN_1000eae10(*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0) + 0x70,
                    &uStackX_10,0x76);
      return uVar3 & 0xffffffff;
    }
  }
  uStackX_10 = param_1;
  uStackX_18 = param_3;
  uStackX_20 = param_4;
  uVar3 = invoke_callbacks(0,0x2b,&uStackX_10);
  return uVar3;
}

