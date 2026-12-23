// requested: get_logical_core_count
// resolved: get_logical_core_count @ 1003af1e0


/* WARNING: Removing unreachable block (ram,0x0001003aed72) */

int get_logical_core_count(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  ulonglong uVar4;
  ulonglong *puVar5;
  longlong lVar6;
  uint auStackX_10 [2];
  ulonglong *puStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  
  puStack_38 = (ulonglong *)0x0;
  uStack_30 = 0;
  uStack_28 = 0;
  auStackX_10[0] = 0;
  iVar1 = GetLogicalProcessorInformation(0,auStackX_10);
  do {
    if (iVar1 == 1) {
      iVar1 = 0;
      for (puVar5 = puStack_38;
          puVar5 < (ulonglong *)((ulonglong)auStackX_10[0] + (longlong)puStack_38);
          puVar5 = puVar5 + 4) {
        if ((int)puVar5[1] == 0) {
          iVar2 = 0;
          uVar4 = 0x8000000000000000;
          lVar6 = 0x20;
          do {
            iVar3 = iVar2 + 1;
            if ((uVar4 & *puVar5) == 0) {
              iVar3 = iVar2;
            }
            iVar2 = iVar3 + 1;
            if ((*puVar5 & uVar4 >> 1) == 0) {
              iVar2 = iVar3;
            }
            uVar4 = uVar4 >> 2 | uVar4 << 0x3e;
            lVar6 = lVar6 + -1;
          } while (lVar6 != 0);
          iVar1 = iVar1 + iVar2;
        }
      }
code_r0x0001003aed7d:
      if (puStack_38 != (ulonglong *)0x0) {
        uStack_30 = 0;
        func_0x0001003afc60(puStack_38);
      }
      return iVar1;
    }
    iVar1 = GetLastError();
    if (iVar1 != 0x7a) {
      iVar1 = -1;
      goto code_r0x0001003aed7d;
    }
    uVar4 = (ulonglong)auStackX_10[0];
    if (uStack_30 < uVar4) {
      if (uStack_28 < uVar4) {
        puStack_38 = (ulonglong *)qvector_reserve(&puStack_38,puStack_38,auStackX_10[0],1);
      }
      func_0x0001015f0dcc((longlong)puStack_38 + uStack_30,0,uVar4 - uStack_30);
      uStack_30 = uVar4;
    }
    else if ((uVar4 != uStack_30) && (uVar4 < uStack_30)) {
      uStack_30 = uVar4;
    }
    iVar1 = GetLogicalProcessorInformation(puStack_38);
  } while( true );
}

