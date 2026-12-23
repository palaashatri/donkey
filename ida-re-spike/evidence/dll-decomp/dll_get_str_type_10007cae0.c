// requested: get_str_type
// resolved: get_str_type @ 10007cae0


int get_str_type(ulonglong param_1)

{
  undefined8 *puVar1;
  int iVar2;
  longlong lVar3;
  int aiStackX_8 [2];
  ulonglong uStackX_10;
  
                    /* 0x7cae0  798  get_str_type */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 != 0xffffffffffffffff) {
    lVar3 = FUN_1001da070(*puVar1,0x1d);
    param_1 = lVar3 + param_1;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar2 = (int)(param_1 >> 0x20), iVar2 == -1 || (iVar2 == 1)))) {
      param_1 = param_1 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  uStackX_10 = param_1;
  lVar3 = FUN_100363a30(&uStackX_10,*puVar1,0x10,aiStackX_8,4,0x41);
  if (lVar3 < 1) {
    return -1;
  }
  return aiStackX_8[0] + -1;
}

