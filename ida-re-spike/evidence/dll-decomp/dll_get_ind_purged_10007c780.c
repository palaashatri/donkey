// requested: get_ind_purged
// resolved: get_ind_purged @ 10007c780


longlong get_ind_purged(ulonglong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  ulonglong uStackX_8;
  longlong lStackX_10;
  
                    /* 0x7c780  666  get_ind_purged */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 != 0xffffffffffffffff) {
    lVar4 = FUN_1001da070(*puVar1,0x1d);
    param_1 = lVar4 + param_1;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar3 = (int)(param_1 >> 0x20), iVar3 == -1 || (iVar3 == 1)))) {
      param_1 = param_1 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  uStackX_8 = param_1;
  cVar2 = func_0x000100363b10(&uStackX_8,*puVar1,&lStackX_10,0xf,0x41);
  if (cVar2 == '\0') {
    return -1;
  }
  return lStackX_10 + -1;
}

