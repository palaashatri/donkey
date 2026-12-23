// requested: find_binary
// resolved: find_binary @ 1001ed730


undefined8
find_binary(ulonglong param_1,ulonglong param_2,char *param_3,undefined4 param_4,uint param_5,
           undefined4 param_6)

{
  char cVar1;
  ulonglong uVar2;
  longlong lVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined8 in_stack_ffffffffffffffa8;
  undefined4 uVar8;
  longlong lStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  
                    /* 0x1ed730  433  find_binary */
  uVar8 = (undefined4)((ulonglong)in_stack_ffffffffffffffa8 >> 0x20);
  uVar4 = 0xffffffffffffffff;
  if ((param_3 != (char *)0x0) && (*param_3 != '\0')) {
    uVar2 = param_1;
    uVar5 = param_2;
    if (param_1 <= param_2) {
      uVar2 = param_2;
      uVar5 = param_1;
    }
    uVar7 = 0xffffffffffffffff;
    if ((param_5 & 2) != 0) {
      if ((param_5 & 1) == 0) {
        uVar7 = func_0x00010007e590(uVar2,param_2,0xffffffffffffffff);
        uVar2 = uVar7;
      }
      else {
        uVar7 = func_0x00010007db70(uVar5);
        uVar5 = uVar7;
      }
      if (uVar7 == 0xffffffffffffffff) {
        return 0xffffffffffffffff;
      }
    }
    lStack_38 = 0;
    lStack_30 = 0;
    uStack_28 = 0;
    cVar1 = FUN_1001ea160(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&lStack_38,uVar7,param_3,
                          CONCAT44(uVar8,param_4),param_6,0);
    if (cVar1 != '\0') {
      uVar4 = bin_search(uVar5,uVar2,&lStack_38,
                         (param_5 >> 1 & 8 | param_5 & 0x24) >> 2 | (~param_5 & 1) << 4,0);
    }
    if (lStack_38 != 0) {
      if (lStack_30 != 0) {
        lVar3 = 0;
        lVar6 = lStack_30;
        do {
          FUN_100089690(lStack_38 + lVar3);
          lVar3 = lVar3 + 0x50;
          lVar6 = lVar6 + -1;
        } while (lVar6 != 0);
      }
      lStack_30 = 0;
      func_0x0001003afc60();
    }
  }
  return uVar4;
}

