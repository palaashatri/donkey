// requested: find_extlang
// resolved: find_extlang @ 10034c810


longlong find_extlang(ulonglong *param_1,int param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  int iVar3;
  longlong lVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong *plVar7;
  ulonglong uVar8;
  
                    /* 0x34c810  446  find_extlang */
  uVar2 = uRam0000000101fe5ad0;
  lVar6 = 0;
  if (param_1 != (ulonglong *)0x0) {
    qmutex_lock(uRam0000000101fe5ad0);
    if (param_2 == 2) {
      if ((*param_1 < uRam0000000101fe5ae0) && (lVar6 = plRam0000000101fe5ad8[*param_1], lVar6 != 0)
         ) {
        *(int *)(lVar6 + 0xc) = *(int *)(lVar6 + 0xc) + 1;
      }
    }
    else {
      plVar5 = plRam0000000101fe5ad8;
      plVar7 = plRam0000000101fe5ad8;
      uVar8 = uRam0000000101fe5ae0;
      if (plRam0000000101fe5ad8 != plRam0000000101fe5ad8 + uRam0000000101fe5ae0) {
        do {
          lVar1 = *plVar7;
          if (lVar1 != 0) {
            lVar4 = 0x18;
            if (param_2 != 0) {
              lVar4 = 0x10;
            }
            if (*(longlong *)(lVar4 + lVar1) != 0) {
              iVar3 = _stricmp(param_1);
              if (iVar3 == 0) {
                *(int *)(lVar1 + 0xc) = *(int *)(lVar1 + 0xc) + 1;
                lVar6 = lVar1;
                break;
              }
              plVar5 = plRam0000000101fe5ad8;
              uVar8 = uRam0000000101fe5ae0;
            }
          }
          plVar7 = plVar7 + 1;
        } while (plVar7 != plVar5 + uVar8);
      }
    }
    qmutex_unlock(uVar2);
  }
  return lVar6;
}

