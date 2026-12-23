// requested: ea2node
// resolved: ea2node @ 10007c1d0


ulonglong ea2node(longlong param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  longlong lVar3;
  ulonglong uVar4;
  int iVar5;
  
                    /* 0x7c1d0  380  ea2node */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == -1) {
    uVar4 = 0xffffffffffffffff;
  }
  else {
    lVar3 = FUN_1001da070(*puVar1,0x1d);
    lVar2 = puVar1[3];
    uVar4 = lVar3 + param_1;
    if ((*(int *)(lVar2 + 0x18) == 4) &&
       ((iVar5 = (int)(uVar4 >> 0x20), iVar5 == -1 || (iVar5 == 1)))) {
      return uVar4 & *(ulonglong *)(lVar2 + 0x10);
    }
  }
  return uVar4;
}

