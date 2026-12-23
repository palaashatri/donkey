// requested: for_all_extlangs
// resolved: for_all_extlangs @ 10034c910


longlong for_all_extlangs(undefined8 *param_1,char param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 uVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  int iVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  int iVar8;
  longlong lVar9;
  undefined8 uVar10;
  
                    /* 0x34c910  483  for_all_extlangs */
  uVar1 = uRam0000000101fe5ad0;
  qmutex_lock(uRam0000000101fe5ad0);
  uVar3 = uRam0000000101fe5af0;
  uVar6 = 0;
  iVar4 = 0;
  iVar8 = 0;
  uVar7 = uRam0000000101fe5ae0;
  if (uRam0000000101fe5ae0 != 0) {
    lVar9 = 0;
    iVar4 = 0;
    do {
      uVar2 = uRam0000000101fe5ad0;
      lVar5 = *(longlong *)(lVar9 + lRam0000000101fe5ad8);
      if (lVar5 != 0) {
        if (param_2 != '\0') {
          uVar10 = uRam0000000101fe5ad0;
          qmutex_lock(uRam0000000101fe5ad0);
          uVar7 = 0;
          if (uRam0000000101fe5ae0 != 0) {
            do {
              if (*(longlong *)(lRam0000000101fe5ad8 + uVar7 * 8) == lVar5) break;
              uVar7 = uVar7 + 1;
            } while (uVar7 < uRam0000000101fe5ae0);
          }
          if ((uVar7 != uRam0000000101fe5ae0) && (uRam0000000101fe5af0 != uVar7)) {
            uRam0000000101fe5af0 = uVar7;
            func_0x0001000a3360(2,lVar5,uVar7,param_4,uVar10);
          }
          qmutex_unlock(uVar2);
        }
        iVar4 = (**(code **)*param_1)(param_1,lVar5);
        uVar7 = uRam0000000101fe5ae0;
        if (iVar4 != 0) break;
      }
      iVar8 = iVar8 + 1;
      lVar9 = lVar9 + 8;
    } while ((ulonglong)(longlong)iVar8 < uVar7);
  }
  uVar2 = uRam0000000101fe5ad0;
  if ((param_2 != '\0') && (uVar3 < uVar7)) {
    lVar9 = *(longlong *)(lRam0000000101fe5ad8 + uVar3 * 8);
    qmutex_lock(uRam0000000101fe5ad0);
    lVar5 = 0x101f6cd00;
    if (lVar9 != 0) {
      lVar5 = lVar9;
    }
    if (uRam0000000101fe5ae0 != 0) {
      do {
        if (*(longlong *)(lRam0000000101fe5ad8 + uVar6 * 8) == lVar5) break;
        uVar6 = uVar6 + 1;
      } while (uVar6 < uRam0000000101fe5ae0);
    }
    if ((uVar6 != uRam0000000101fe5ae0) && (uRam0000000101fe5af0 != uVar6)) {
      uRam0000000101fe5af0 = uVar6;
      func_0x0001000a3360(2,lVar5,uVar6 & 0xffffffff);
    }
    qmutex_unlock(uVar2);
  }
  qmutex_unlock(uVar1);
  return (longlong)iVar4;
}

