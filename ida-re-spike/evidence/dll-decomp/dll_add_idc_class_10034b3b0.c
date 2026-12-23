// requested: add_idc_class
// resolved: add_idc_class @ 10034b3b0


longlong * add_idc_class(longlong param_1,longlong param_2)

{
  undefined4 uVar1;
  undefined8 uVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong lVar5;
  undefined8 uVar6;
  undefined4 uVar7;
  ulonglong uVar8;
  
                    /* 0x34b3b0  17  add_idc_class */
  lVar3 = FUN_10034a670();
  uVar2 = uRam0000000101fe5a88;
  if (param_1 == 0) {
    plVar4 = (longlong *)0x0;
  }
  else {
    qmutex_lock(uRam0000000101fe5a88);
    plVar4 = (longlong *)FUN_100349fc0(lVar3,param_1);
    if (plVar4 == (longlong *)0x0) {
      plVar4 = (longlong *)FUN_1015ef998(0x40);
      uVar7 = 0;
      if (plVar4 == (longlong *)0x0) {
        plVar4 = (longlong *)0x0;
      }
      else {
        uVar1 = *(undefined4 *)(lVar3 + 0x48);
        *plVar4 = 0;
        plVar4[1] = 0;
        lVar5 = FUN_1015ef998(0x40);
        *(longlong *)lVar5 = lVar5;
        *(longlong *)(lVar5 + 8) = lVar5;
        *(longlong *)(lVar5 + 0x10) = lVar5;
        *(undefined2 *)(lVar5 + 0x18) = 0x101;
        *plVar4 = lVar5;
        *(undefined4 *)(plVar4 + 2) = 0;
        *(undefined4 *)((longlong)plVar4 + 0x14) = uVar1;
        plVar4[3] = 0;
        plVar4[4] = 0;
        plVar4[5] = 0;
        plVar4[6] = -1;
        *(undefined4 *)(plVar4 + 7) = 0xffffffff;
      }
      lVar5 = func_0x0001015f0e20(param_1);
      if (lVar5 == 0) {
        plVar4[4] = 0;
      }
      else {
        FUN_10002b4d0(plVar4 + 3,param_1,lVar5);
      }
      if (param_2 != 0) {
        uVar7 = *(undefined4 *)(param_2 + 0x14);
      }
      *(undefined4 *)(plVar4 + 2) = uVar7;
      uVar8 = *(longlong *)(lVar3 + 0x48) + 1;
      if (*(ulonglong *)(lVar3 + 0x50) < uVar8) {
        uVar6 = qvector_reserve(lVar3 + 0x40,*(undefined8 *)(lVar3 + 0x40),uVar8,8);
        *(undefined8 *)(lVar3 + 0x40) = uVar6;
      }
      *(longlong **)(*(longlong *)(lVar3 + 0x40) + *(longlong *)(lVar3 + 0x48) * 8) = plVar4;
      *(longlong *)(lVar3 + 0x48) = *(longlong *)(lVar3 + 0x48) + 1;
    }
    qmutex_unlock(uVar2);
  }
  return plVar4;
}

