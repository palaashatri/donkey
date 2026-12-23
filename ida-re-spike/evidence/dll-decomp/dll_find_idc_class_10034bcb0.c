// requested: find_idc_class
// resolved: find_idc_class @ 10034bcb0


longlong find_idc_class(longlong param_1)

{
  ulonglong uVar1;
  longlong *plVar2;
  undefined8 uVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  undefined *puVar7;
  longlong *plVar8;
  int iVar9;
  
                    /* 0x34bcb0  450  find_idc_class */
  lVar6 = FUN_10034a670();
  uVar3 = uRam0000000101fe5a88;
  if (param_1 == 0) {
    lVar5 = 0;
  }
  else {
    qmutex_lock(uRam0000000101fe5a88);
    lVar5 = 0;
    iVar9 = 0;
    uVar1 = *(ulonglong *)(lVar6 + 0x48);
    if (uVar1 != 0) {
      plVar2 = *(longlong **)(lVar6 + 0x40);
      plVar8 = plVar2;
      do {
        puVar7 = &UNK_10198c24b;
        if (*(longlong *)(*plVar8 + 0x20) != 0) {
          puVar7 = *(undefined **)(*plVar8 + 0x18);
        }
        iVar4 = func_0x0001015f0e32(puVar7,param_1);
        if (iVar4 == 0) {
          lVar5 = plVar2[iVar9];
          break;
        }
        iVar9 = iVar9 + 1;
        plVar8 = plVar8 + 1;
      } while ((ulonglong)(longlong)iVar9 < uVar1);
    }
    qmutex_unlock(uVar3);
  }
  return lVar5;
}

