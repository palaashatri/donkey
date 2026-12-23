// requested: del_str_type
// resolved: del_str_type @ 10007bf80


void del_str_type(ulonglong param_1)

{
  undefined8 *puVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uStackX_8;
  
                    /* 0x7bf80  306  del_str_type */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 != 0xffffffffffffffff) {
    lVar3 = FUN_1001da070(*puVar1,0x1d);
    param_1 = lVar3 + param_1;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar2 = (int)(param_1 >> 0x20), iVar2 == -1 || (iVar2 == 1)))) {
      param_1 = param_1 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  uStackX_8 = param_1;
  func_0x000100363930(&uStackX_8,*puVar1,0x10,0x41);
  return;
}

