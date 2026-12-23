// requested: deep_copy_idcv
// resolved: deep_copy_idcv @ 100345be0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong deep_copy_idcv(char *param_1,char *param_2,undefined8 param_3,undefined8 param_4)

{
  int *piVar1;
  char cVar2;
  longlong *plVar3;
  longlong lVar4;
  code *pcVar5;
  longlong *plVar6;
  ulonglong uVar7;
  longlong *plVar8;
  longlong lVar9;
  undefined8 uVar10;
  longlong unaff_GS_OFFSET;
  longlong *plVar11;
  longlong *plVar12;
  
                    /* 0x345be0  274  deep_copy_idcv */
  if (*param_2 == '\x05') {
    plVar8 = (longlong *)FUN_1015ef998(0x18);
    if (plVar8 == (longlong *)0x0) {
      plVar8 = (longlong *)0x0;
    }
    else {
      plVar3 = *(longlong **)(param_2 + 8);
      *plVar8 = 0;
      plVar8[1] = 0;
      plVar11 = plVar8;
      plVar12 = plVar8;
      lVar9 = FUN_1015ef998(0x58);
      *(longlong *)lVar9 = lVar9;
      *(longlong *)(lVar9 + 8) = lVar9;
      *(longlong *)(lVar9 + 0x10) = lVar9;
      *(undefined2 *)(lVar9 + 0x18) = 0x101;
      *plVar8 = lVar9;
      uVar10 = FUN_10033cd10(plVar8,*(undefined8 *)(*plVar3 + 8),lVar9,param_4,plVar11,plVar12);
      *(undefined8 *)(*plVar8 + 8) = uVar10;
      plVar8[1] = plVar3[1];
      plVar11 = (longlong *)*plVar8;
      plVar12 = (longlong *)plVar11[1];
      if (*(char *)((longlong)plVar12 + 0x19) == '\0') {
        cVar2 = *(char *)(*plVar12 + 0x19);
        plVar6 = (longlong *)*plVar12;
        while (cVar2 == '\0') {
          cVar2 = *(char *)(*plVar6 + 0x19);
          plVar12 = plVar6;
          plVar6 = (longlong *)*plVar6;
        }
        *plVar11 = (longlong)plVar12;
        lVar9 = *(longlong *)(*plVar8 + 8);
        lVar4 = *(longlong *)(lVar9 + 0x10);
        cVar2 = *(char *)(lVar4 + 0x19);
        while (cVar2 == '\0') {
          cVar2 = *(char *)(*(longlong *)(lVar4 + 0x10) + 0x19);
          lVar9 = lVar4;
          lVar4 = *(longlong *)(lVar4 + 0x10);
        }
        *(longlong *)(*plVar8 + 0x10) = lVar9;
      }
      else {
        *plVar11 = (longlong)plVar11;
        *(longlong *)(*plVar8 + 0x10) = *plVar8;
      }
      *(undefined4 *)(plVar8 + 2) = 1;
      *(undefined4 *)((longlong)plVar8 + 0x14) = *(undefined4 *)((longlong)plVar3 + 0x14);
    }
    free_idcv(param_1);
    *param_1 = '\x05';
    *(longlong **)(param_1 + 8) = plVar8;
    return 0;
  }
  if (param_1 != param_2) {
    if ((*param_1 == '\n') && (param_1 = (char *)deref_idcv(param_1,1), param_1 == (char *)0x0)) {
      return (ulonglong)
             *(uint *)(*(longlong *)
                        (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108
                      );
    }
    free_idcv(param_1);
    cVar2 = *param_2;
    *param_1 = cVar2;
    switch(cVar2) {
    case '\x02':
    case '\b':
    case '\t':
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      break;
    case '\x03':
    case '\n':
      uVar10 = *(undefined8 *)(param_2 + 0x10);
      *(undefined8 *)(param_1 + 8) = *(undefined8 *)(param_2 + 8);
      *(undefined8 *)(param_1 + 0x10) = uVar10;
      return 0;
    default:
      if (under_debugger == '\0') {
        interr(0x11b);
        pcVar5 = (code *)swi(3);
        uVar7 = (*pcVar5)();
        return uVar7;
      }
      pcVar5 = (code *)swi(3);
      uVar7 = (*pcVar5)();
      return uVar7;
    case '\x05':
      lVar9 = *(longlong *)(param_2 + 8);
      *(longlong *)(param_1 + 8) = lVar9;
      piVar1 = (int *)(lVar9 + 0x10);
      *piVar1 = *piVar1 + 1;
      return 0;
    case '\x06':
      *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
      return 0;
    case '\a':
      FUN_10002dfd0(param_1 + 8,param_2 + 8);
      return 0;
    }
  }
  return 0;
}

