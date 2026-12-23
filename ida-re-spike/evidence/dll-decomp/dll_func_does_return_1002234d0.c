// requested: func_does_return
// resolved: func_does_return @ 1002234d0


ulonglong func_does_return(undefined8 param_1)

{
  longlong *plVar1;
  longlong lVar2;
  char cVar3;
  uint uVar4;
  longlong lVar5;
  ulonglong uVar6;
  
                    /* 0x2234d0  500  func_does_return */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x630);
  lVar5 = FUN_10013ab00(plVar1 + 0xb1,param_1);
  if (lVar5 == 0) {
code_r0x000100223539:
    if (lVar5 == 0) {
      uVar4 = func_0x00010007c440(param_1);
      uVar6 = (ulonglong)(uVar4 >> 0x16);
      goto code_r0x000100223589;
    }
  }
  else if ((*(uint *)(lVar5 + 0x10) >> 0xf & 1) != 0) {
    lVar5 = FUN_10013ab00(plVar1 + 0xb1,*(undefined8 *)(lVar5 + 0x18));
    goto code_r0x000100223539;
  }
  if ((*(uint *)(lVar5 + 0x10) >> 9 & 1) != 0) {
    cVar3 = FUN_10013b170(plVar1 + 0xb1,lVar5);
    if ((cVar3 != '\0') && (*(int *)(lVar2 + 0x34) < 0x200)) {
      *(int *)(lVar2 + 0x34) = *(int *)(lVar2 + 0x34) + 1;
      FUN_10021fd20(*plVar1,lVar5);
      *(int *)(lVar2 + 0x34) = *(int *)(lVar2 + 0x34) + -1;
    }
  }
  uVar6 = (ulonglong)*(byte *)(lVar5 + 0x10);
code_r0x000100223589:
  return CONCAT71((int7)(uVar6 >> 8),~(byte)uVar6) & 0xffffffffffffff01;
}

