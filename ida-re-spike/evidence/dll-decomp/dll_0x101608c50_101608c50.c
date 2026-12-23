// requested: 0x101608c50
// resolved: FUN_101608c50 @ 101608c50


longlong FUN_101608c50(longlong param_1,ushort *param_2)

{
  int *piVar1;
  char *pcVar2;
  undefined2 uVar3;
  ushort uVar4;
  code *pcVar5;
  char cVar6;
  undefined1 uVar7;
  int iVar8;
  int iVar9;
  longlong lVar10;
  longlong lVar11;
  longlong lVar12;
  undefined8 uVar13;
  uint uVar14;
  ulonglong uVar15;
  
  pcVar2 = (char *)(param_1 + 0x16ac);
  if (*pcVar2 == '\0') {
    return 0;
  }
  *pcVar2 = '\0';
  if (*(short *)(param_1 + 0x660) == -1) {
    *(undefined2 *)(param_1 + 0x662) = 1;
    *(longlong *)(param_1 + 0xa68) = param_1 + 0x668;
    FUN_10160c560(param_1,param_1 + 0x668,*(undefined4 *)(param_1 + 0x24));
    cVar6 = FUN_101609150(param_1,param_2);
    if (cVar6 == '\0') {
      *pcVar2 = '\x01';
      return 0;
    }
    lVar10 = FUN_101607990(param_1);
    lVar11 = FUN_101607990(param_1);
    FUN_101608570(*(undefined8 *)(lVar11 + 8),param_1 + 0xa70,(longlong)*(int *)(lVar10 + 0x18));
    *pcVar2 = '\x01';
    return param_1 + 0xa70;
  }
  if (0x204 < *param_2) {
    uRam0000000101feed28 = 0x12;
    FUN_101606650(0x12,0);
    pcVar5 = (code *)swi(3);
    lVar10 = (*pcVar5)();
    return lVar10;
  }
  lVar10 = 0;
  if ((*(longlong *)(param_1 + 8) != 0) && (*(int *)(param_1 + 0x18) != 0)) {
    if ((*(short *)(param_1 + 0x662) < 2) ||
       (lVar11 = FUN_101607990(), *(int *)**(undefined8 **)(lVar11 + 8) != 0)) {
code_r0x000101608eb0:
      *(undefined2 *)(param_1 + 0x662) = 1;
      *(longlong *)(param_1 + 0xa68) = param_1 + 0x668;
      FUN_10160c560(param_1,param_1 + 0x668,*(undefined4 *)(param_1 + 0x24));
      cVar6 = FUN_101608f80(param_1,param_2);
    }
    else {
      lVar12 = FUN_10160c510(param_1);
      iVar9 = *(int *)(lVar12 + 0x18);
      uVar15 = (ulonglong)iVar9;
      lVar11 = **(longlong **)(lVar12 + 8);
      if (iVar9 == *(short *)(lVar11 + 4)) goto code_r0x000101608eb0;
      uVar13 = FUN_101608ba0(lVar11,uVar15);
      iVar8 = FUN_1016120f0(param_2,uVar13);
      if (iVar8 == 0) {
code_r0x000101608d7e:
        FUN_10160c610(param_1,*(short *)(param_1 + 0x662) + -1);
        cVar6 = FUN_101609390(lVar12,uVar15 & 0xffffffff,0);
      }
      else {
        if ((-1 < iVar8) || (iVar9 == 0)) goto code_r0x000101608eb0;
        uVar15 = (ulonglong)(iVar9 - 1U);
        uVar13 = FUN_101608ba0(lVar11,(longlong)(int)(iVar9 - 1U));
        iVar9 = FUN_1016120f0(param_2,uVar13);
        if (iVar9 == 0) goto code_r0x000101608d7e;
        if (iVar9 < 1) goto code_r0x000101608eb0;
        lVar12 = FUN_101607990(param_1);
        piVar1 = (int *)(lVar12 + 0x18);
        lVar11 = **(longlong **)(lVar12 + 8);
        if (*(char *)(param_1 + 0x107c) == '\0') {
          cVar6 = FUN_10160fba0(lVar11,piVar1,param_2,0,0,(int)*(short *)(lVar11 + 4));
        }
        else {
          iVar9 = *piVar1;
          uVar15 = (ulonglong)iVar9;
          iVar8 = FUN_101608ab0(param_2,param_1 + 0xa70,0);
          if (iVar8 == 0) {
            uVar3 = *(undefined2 *)(lVar11 + 6 + uVar15 * 6);
            if ((iVar9 < 0) || ((ulonglong)(longlong)*(short *)(lVar11 + 4) <= uVar15)) {
              if (under_debugger == '\0') {
                interr(0x343);
                pcVar5 = (code *)swi(3);
                lVar10 = (*pcVar5)();
                return lVar10;
              }
              pcVar5 = (code *)swi(3);
              lVar10 = (*pcVar5)();
              return lVar10;
            }
            *piVar1 = iVar9;
            *(undefined1 *)(lVar12 + 0x1c) = 1;
            *(undefined2 *)(lVar12 + 0x1e) = uVar3;
            cVar6 = '\x01';
          }
          else if (iVar8 < 1) {
            cVar6 = FUN_10160fba0(lVar11,piVar1,param_2,0,0,iVar9);
          }
          else {
            uVar14 = iVar8 - 1;
            uVar4 = *(ushort *)(lVar11 + (uVar15 + 1) * 6);
            if ((int)(uint)uVar4 < (int)uVar14) {
              uVar14 = (uint)uVar4;
            }
            cVar6 = FUN_10160fba0(lVar11,piVar1,param_2,uVar14 & 0xffff,iVar9,
                                  (int)*(short *)(lVar11 + 4));
          }
        }
      }
    }
    if (cVar6 != '\0') {
      lVar11 = FUN_101607990(param_1);
      lVar12 = FUN_101607990(param_1);
      lVar10 = param_1 + 0xa70;
      lVar11 = FUN_10160f780(*(undefined8 *)(lVar12 + 8),lVar10,(longlong)*(int *)(lVar11 + 0x18),0)
      ;
      if (lVar11 != lVar10) {
        FUN_101611fb0(lVar10,lVar11);
      }
      uVar7 = 1;
      goto code_r0x000101608f25;
    }
  }
  uVar7 = 0;
code_r0x000101608f25:
  *(undefined1 *)(param_1 + 0x107c) = uVar7;
  *pcVar2 = '\x01';
  return lVar10;
}

