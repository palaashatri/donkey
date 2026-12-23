// requested: set_default_sreg_value
// resolved: set_default_sreg_value @ 10010ce50


ulonglong set_default_sreg_value(undefined8 *param_1,int param_2,longlong param_3)

{
  longlong *plVar1;
  longlong lVar2;
  int iVar3;
  undefined8 *puVar4;
  ulonglong uVar5;
  
                    /* 0x10ce50  1621  set_default_sreg_value */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar5 = plVar1[2];
  if (((param_2 < *(int *)(uVar5 + 0x44)) || (*(int *)(uVar5 + 0x48) < param_2)) ||
     (param_2 == *(int *)(uVar5 + 0x50))) {
    return uVar5 & 0xffffffffffffff00;
  }
  if (param_1 != (undefined8 *)0x0) {
    lVar2 = *plVar1;
    iVar3 = param_2 - *(int *)(lVar2 + 0x3c4);
    if (param_1[(longlong)iVar3 + 7] == param_3) {
      uVar5 = CONCAT71((int7)(int3)((uint)iVar3 >> 8),1);
    }
    else {
      param_1[(longlong)iVar3 + 7] = param_3;
      update_segm(param_1);
      auto_mark_range(*param_1,param_1[1],0x28);
      uVar5 = FUN_100105090(lVar2,*param_1,param_2,param_3,4,0);
    }
    return uVar5;
  }
  puVar4 = (undefined8 *)FUN_10013a830(plVar1 + 0xa7);
  while( true ) {
    if (puVar4 == (undefined8 *)0x0) {
      return 1;
    }
    uVar5 = FUN_10010b0b0(*plVar1,puVar4,param_2,param_3);
    if ((char)uVar5 == '\0') break;
    puVar4 = (undefined8 *)FUN_10013b240(plVar1 + 0xa7,*puVar4);
  }
  return uVar5 & 0xffffffffffffff00;
}

