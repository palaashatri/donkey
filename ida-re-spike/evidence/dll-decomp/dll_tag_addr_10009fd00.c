// requested: tag_addr
// resolved: tag_addr @ 10009fd00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void tag_addr(longlong *param_1,undefined8 param_2,char param_3)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  ulonglong uVar4;
  undefined1 auStack_58 [32];
  undefined2 uStack_38;
  undefined1 auStack_36 [22];
  ulonglong uStack_20;
  
                    /* 0x9fd00  1759  tag_addr */
  uStack_20 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
  uStack_38 = 0x2801;
  qsnprintf(auStack_36,0x11,&UNK_101994c30,param_2);
  lVar1 = func_0x0001015f0e20(&uStack_38);
  if (param_3 == '\0') {
    FUN_10002b430(param_1,&uStack_38,lVar1);
  }
  else {
    lVar3 = param_1[1] + -1;
    if (param_1[1] == 0) {
      lVar3 = 0;
    }
    uVar4 = lVar3 + 1 + lVar1;
    if ((ulonglong)param_1[2] < uVar4) {
      lVar2 = qvector_reserve(param_1,*param_1,uVar4,1);
      *param_1 = lVar2;
    }
    param_1[1] = uVar4;
    *(undefined1 *)(*param_1 + lVar3 + lVar1) = 0;
    if (lVar3 != 0) {
      func_0x0001015f0dc6(*param_1 + lVar1,*param_1,lVar3);
    }
    func_0x0001015f0dc6(*param_1,&uStack_38,lVar1);
  }
  FUN_1015efaf0(uStack_20 ^ (ulonglong)auStack_58);
  return;
}

