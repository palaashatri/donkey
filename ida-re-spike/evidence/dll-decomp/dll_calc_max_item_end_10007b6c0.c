// requested: calc_max_item_end
// resolved: calc_max_item_end @ 10007b6c0


ulonglong calc_max_item_end(ulonglong param_1,uint param_2)

{
  longlong lVar1;
  uint extraout_var;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  code *pcVar5;
  uint uStack_18;
  uint uStack_14;
  undefined4 uStack_10;
  char cStack_c;
  
                    /* 0x7b6c0  135  calc_max_item_end */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar2 = FUN_10013ab00(lVar1 + 0x538,param_1);
  if (lVar2 == 0) {
    return param_1;
  }
  uVar4 = *(ulonglong *)(lVar2 + 8);
  if ((param_2 & 1) != 0) {
    uVar3 = FUN_10009bd70(lVar1,param_1);
    if (uVar3 < uVar4) {
      uVar4 = uVar3;
    }
  }
  uStack_10 = 0;
  cStack_c = '\0';
  uStack_14 = param_2;
  if (*(longlong *)(lVar1 + 0x288) == 0) {
    FUN_10006d8f0(lVar1,param_1,1);
    uStack_18 = extraout_var & 1;
  }
  else {
    uStack_18 = 0xffffffff;
  }
  pcVar5 = (code *)&UNK_10006b550;
  if ((param_2 & 0xe) != 0) {
    pcVar5 = FUN_100070850;
  }
  uVar3 = FUN_100073da0(lVar1,param_1,uVar4,pcVar5,&uStack_18);
  if (uVar3 < uVar4) {
    uVar4 = uVar3;
  }
  if (cStack_c != '\0') {
    uVar4 = param_1;
  }
  return uVar4;
}

