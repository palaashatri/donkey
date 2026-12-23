// requested: get_entry
// resolved: get_entry @ 10024d7a0


ulonglong get_entry(undefined8 param_1)

{
  undefined8 *puVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uVar4;
  
                    /* 0x24d7a0  588  get_entry */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lVar3 = func_0x000100363820(puVar1 + 0xf8,*puVar1,param_1,0x41);
  uVar4 = lVar3 - 1;
  if (uVar4 != 0xffffffffffffffff) {
    lVar3 = FUN_1001da070(*puVar1,0x1d);
    uVar4 = uVar4 - lVar3;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar2 = (int)(uVar4 >> 0x20), iVar2 == -1 || (iVar2 == 1)))) {
      uVar4 = uVar4 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  return uVar4;
}

