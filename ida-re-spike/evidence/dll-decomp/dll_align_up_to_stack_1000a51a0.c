// requested: align_up_to_stack
// resolved: align_up_to_stack @ 1000a51a0


ulonglong align_up_to_stack(longlong param_1,ulonglong param_2)

{
  uint uVar1;
  longlong lVar2;
  ulonglong uVar3;
  longlong lVar4;
  int iVar5;
  byte bVar6;
  
                    /* 0xa51a0  40  align_up_to_stack */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d8f0(lVar2,param_1,4);
  if ((uVar3 & 0x600) == 0) {
    lVar4 = FUN_10013ab00(lVar2 + 0x538,param_1);
    if (lVar4 == 0) {
      uVar1 = *(uint *)(*(longlong *)(lVar2 + 0x10) + 8);
      if ((uVar1 >> 0xd & 1) == 0) {
        bVar6 = (uVar1 & 0x2002) != 0;
      }
      else {
        bVar6 = 2;
      }
    }
    else {
      bVar6 = *(byte *)(lVar4 + 0x2b);
    }
    iVar5 = 2 << (bVar6 & 0x1f);
    if (param_2 == 0xffffffffffffffff) {
      param_2 = param_1 + 1;
    }
    if (param_2 - param_1 < (ulonglong)(longlong)iVar5) {
      do {
        if (((param_2 & (longlong)(iVar5 + -1)) == 0) ||
           (uVar3 = FUN_10006d8f0(lVar2,param_2,4), (uVar3 & 0x600) != 0)) break;
        param_2 = param_2 + 1;
      } while (param_2 - param_1 < (ulonglong)(longlong)iVar5);
    }
  }
  uVar3 = param_1 + 1;
  if (param_2 != 0xffffffffffffffff) {
    uVar3 = param_2;
  }
  return uVar3;
}

