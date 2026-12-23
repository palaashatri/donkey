// requested: clr_node_info
// resolved: clr_node_info @ 10024b520


void clr_node_info(undefined8 param_1,uint param_2,byte param_3)

{
  undefined8 uVar1;
  byte bVar2;
  undefined8 uVar3;
  ulonglong uVar4;
  byte bVar5;
  undefined8 uStack_48;
  undefined8 uStack_40;
  int iStack_38;
  longlong lStack_30;
  longlong lStack_28;
  ulonglong uStack_20;
  undefined8 uStack_18;
  
                    /* 0x24b520  189  clr_node_info */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_48 = 0x38;
  uStack_40 = 0xffffffffffffffff;
  iStack_38 = 0;
  uVar4 = 0xffffffffffffffff;
  lStack_30 = -1;
  lStack_28 = 0;
  uStack_20 = 0;
  uStack_18 = 0;
  FUN_100248cf0(uVar1,&uStack_48,param_1,param_2);
  uVar3 = FUN_10006ac40(uVar1);
  if ((param_2 == 0) || (0xffff < (uint)(0xffffffff / (ulonglong)param_2))) {
    uVar4 = (ulonglong)(param_2 << 0x10);
  }
  func_0x000100363fd0(uVar3,uVar4,0x67);
  bVar5 = (int)uStack_40 != -1;
  if (uStack_40._4_4_ != -1) {
    bVar5 = bVar5 | 2;
  }
  if (lStack_30 != -1) {
    bVar5 = bVar5 | 4;
  }
  bVar2 = bVar5 | 8;
  if (uStack_20 < 2) {
    bVar2 = bVar5;
  }
  if (iStack_38 != 0) {
    bVar2 = bVar2 | 0x10;
  }
  if ((~param_3 & bVar2) != 0) {
    FUN_10024b190(uVar1,param_1,param_2,&uStack_48,~param_3 & bVar2);
  }
  if (lStack_28 != 0) {
    uStack_20 = 0;
    func_0x0001003afc60();
  }
  return;
}

