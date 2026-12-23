// requested: get_physical_core_count
// resolved: get_physical_core_count @ 1003af360


/* WARNING: Removing unreachable block (ram,0x0001003aed2c) */
/* WARNING: Removing unreachable block (ram,0x0001003aed40) */
/* WARNING: Removing unreachable block (ram,0x0001003aed46) */
/* WARNING: Removing unreachable block (ram,0x0001003aed49) */
/* WARNING: Removing unreachable block (ram,0x0001003aed55) */
/* WARNING: Removing unreachable block (ram,0x0001003aed58) */
/* WARNING: Removing unreachable block (ram,0x0001003aed62) */

int get_physical_core_count(void)

{
  int iVar1;
  ulonglong uVar2;
  uint auStackX_10 [2];
  ulonglong uStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  
  uStack_38 = 0;
  uStack_30 = 0;
  uStack_28 = 0;
  auStackX_10[0] = 0;
  iVar1 = GetLogicalProcessorInformation(0,auStackX_10);
  do {
    if (iVar1 == 1) {
      iVar1 = 0;
      for (uVar2 = uStack_38; uVar2 < auStackX_10[0] + uStack_38; uVar2 = uVar2 + 0x20) {
        if (*(int *)(uVar2 + 8) == 0) {
          iVar1 = iVar1 + 1;
        }
      }
code_r0x0001003aed7d:
      if (uStack_38 != 0) {
        uStack_30 = 0;
        func_0x0001003afc60(uStack_38);
      }
      return iVar1;
    }
    iVar1 = GetLastError();
    if (iVar1 != 0x7a) {
      iVar1 = -1;
      goto code_r0x0001003aed7d;
    }
    uVar2 = (ulonglong)auStackX_10[0];
    if (uStack_30 < uVar2) {
      if (uStack_28 < uVar2) {
        uStack_38 = qvector_reserve(&uStack_38,uStack_38,auStackX_10[0],1);
      }
      func_0x0001015f0dcc(uStack_38 + uStack_30,0,uVar2 - uStack_30);
      uStack_30 = uVar2;
    }
    else if ((uVar2 != uStack_30) && (uVar2 < uStack_30)) {
      uStack_30 = uVar2;
    }
    iVar1 = GetLogicalProcessorInformation(uStack_38);
  } while( true );
}

