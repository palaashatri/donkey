// requested: set_str_type
// resolved: set_str_type @ 10007eb30


void set_str_type(ulonglong param_1,int param_2)

{
  undefined8 *puVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uStackX_8;
  int aiStackX_18 [4];
  
                    /* 0x7eb30  1687  set_str_type */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  aiStackX_18[0] = param_2 + 1;
  if (param_1 != 0xffffffffffffffff) {
    lVar3 = FUN_1001da070(*puVar1,0x1d);
    param_1 = lVar3 + param_1;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar2 = (int)(param_1 >> 0x20), iVar2 == -1 || (iVar2 == 1)))) {
      param_1 = param_1 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  uStackX_8 = param_1;
  func_0x0001003639d0(&uStackX_8,*puVar1,0x10,aiStackX_18,4,0x41);
  return;
}

