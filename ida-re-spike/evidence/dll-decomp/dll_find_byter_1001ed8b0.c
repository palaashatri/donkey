// requested: find_byter
// resolved: find_byter @ 1001ed8b0


undefined8 find_byter(longlong param_1,longlong param_2,undefined1 param_3,uint param_4)

{
  longlong lVar1;
  undefined8 uVar2;
  longlong *plVar3;
  longlong lVar4;
  longlong lStack_58;
  longlong lStack_50;
  longlong lStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  longlong lStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  
  lStack_48 = 0;
  lStack_40 = 0;
  uStack_38 = 0;
  lStack_48 = qvector_reserve(&lStack_48,0,1,0x50);
  plVar3 = (longlong *)(lStack_40 * 0x50 + lStack_48);
  *plVar3 = 0;
  plVar3[1] = 0;
  plVar3[2] = 0;
  plVar3[3] = 0;
  plVar3[4] = 0;
  plVar3[5] = 0;
  plVar3[6] = 0;
  plVar3[7] = 0;
  plVar3[8] = 0;
  *(undefined4 *)(plVar3 + 9) = 0xffffffff;
  lStack_40 = lStack_40 + 1;
  if ((ulonglong)plVar3[2] < plVar3[1] + 1U) {
    lVar1 = qvector_reserve(plVar3,*plVar3,plVar3[1] + 1U,1);
    *plVar3 = lVar1;
  }
  *(undefined1 *)(plVar3[1] + *plVar3) = param_3;
  plVar3[1] = plVar3[1] + 1;
  lStack_30 = 0;
  lStack_28 = 0;
  uStack_20 = 0;
  lStack_30 = qvector_reserve(&lStack_30,0,1,8);
  *(undefined8 *)(lStack_30 + lStack_28 * 8) = 0;
  lStack_28 = lStack_28 + 1;
  lStack_50 = param_1 + param_2;
  lStack_58 = param_1;
  uVar2 = FUN_1001e97a0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&lStack_58,
                        param_4 & 0xffffffdf | 0x10,&lStack_48,&lStack_30,0);
  if (lStack_30 != 0) {
    lStack_28 = 0;
    func_0x0001003afc60();
    lStack_30 = 0;
    uStack_20 = 0;
  }
  if (lStack_48 != 0) {
    if (lStack_40 != 0) {
      lVar4 = 0;
      lVar1 = lStack_40;
      do {
        FUN_100089690(lStack_48 + lVar4);
        lVar4 = lVar4 + 0x50;
        lVar1 = lVar1 + -1;
      } while (lVar1 != 0);
    }
    lStack_40 = 0;
    func_0x0001003afc60();
  }
  return uVar2;
}

