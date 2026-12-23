// requested: get_tinfo_pdata
// resolved: get_tinfo_pdata @ 1000e1e00


longlong get_tinfo_pdata(longlong *param_1,ulonglong param_2,uint param_3)

{
  longlong *plVar1;
  undefined8 uVar2;
  code *pcVar3;
  char cVar4;
  ulonglong *puVar5;
  longlong *plVar6;
  longlong lVar7;
  longlong lVar8;
  byte bVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  undefined *puVar12;
  ulonglong uStackX_18;
  undefined *puStack_38;
  ulonglong uStack_30;
  longlong lStack_28;
  longlong lStack_20;
  
                    /* 0xe1e00  819  get_tinfo_pdata */
  plVar6 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar2 = *(undefined8 *)(*plVar6 + 0x700);
  uStackX_18 = param_2;
  FUN_1000df720(uVar2);
  switch(param_3) {
  case 0:
  case 1:
  case 2:
  case 5:
  case 6:
  case 8:
    if (uStackX_18 < 0x100) {
      return 0;
    }
    puVar5 = (ulonglong *)FUN_1000d2390(uVar2);
    if ((*(byte *)((longlong)puVar5 + 0x44) & 0x70) == 0x70) {
      if (*puVar5 < 0x100) {
        return 0;
      }
      puVar5 = (ulonglong *)FUN_1000d2390(uVar2);
    }
    if (puVar5 == (ulonglong *)0x0) {
      return 0;
    }
    if ((param_3 & 0xfffffff7) != 0) {
      cVar4 = FUN_1000d7d90(puVar5,*plVar6,uStackX_18 & 0xff,1);
      if (cVar4 == '\0') {
        return 0;
      }
      if (param_3 == 1) {
        if ((*(ushort *)((longlong)puVar5 + 0x44) & 0x200) == 0) {
          return 0;
        }
      }
      else {
        if (param_3 == 5) {
code_r0x0001000d2e36:
          uVar10 = puVar5[9];
          if (uVar10 == 0) {
            return 0;
          }
          if (param_1 != (longlong *)0x0) {
            lVar8 = func_0x0001015f0e20(uVar10);
            if (lVar8 == 0) {
              param_1[1] = 0;
            }
            else {
              FUN_10002b4d0(param_1,uVar10,lVar8);
            }
          }
          if (param_3 == 5) {
            return 2 - (ulonglong)((*(ushort *)((longlong)puVar5 + 0x44) & 0x2000) != 0);
          }
          return 1;
        }
        if (param_3 == 6) {
          if ((*(ushort *)((longlong)puVar5 + 0x44) & 0x2000) != 0) {
            return 0;
          }
          goto code_r0x0001000d2e36;
        }
      }
    }
    cVar4 = FUN_1000d0f90(puVar5,param_1,param_3);
    if (cVar4 != '\0') {
      return 1;
    }
    break;
  case 3:
    uStack_30 = 4;
    puStack_38 = &UNK_101996a68;
    lStack_28 = *plVar6;
    lStack_20 = 0;
    FUN_1000e06b0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),&puStack_38,0,&uStackX_18,0,0);
    if (param_1 != (longlong *)0x0) {
      *param_1 = lStack_20;
    }
    if (lStack_20 == 0) {
      return 0;
    }
    return 1;
  case 4:
    lVar8 = FUN_1000d3410(uVar2,uStackX_18);
    if ((lVar8 != 0) && (*(longlong *)(lVar8 + 8) != 0)) {
      if (param_1 == (longlong *)0x0) {
        return 1;
      }
      FUN_1000c5cb0(param_1);
      return 1;
    }
    break;
  case 7:
    plVar6 = (longlong *)FUN_1000d3410(uVar2);
    if ((plVar6 != (longlong *)0x0) &&
       ((bVar9 = *(byte *)((longlong)plVar6 + 0x46) & 0x3f, bVar9 == 0xd || (bVar9 == 0x1d)))) {
      plVar6 = (longlong *)*plVar6;
      uVar10 = 0;
      uStack_30 = 0;
      puVar12 = (undefined *)0xffffffffffffffff;
      puStack_38 = (undefined *)0xffffffffffffffff;
      uVar11 = 0;
      if (plVar6[1] == 0) {
        return 1;
      }
      lVar8 = 0;
      do {
        lVar7 = *plVar6 + lVar8;
        if (puVar12 == (undefined *)0xffffffffffffffff) {
code_r0x0001000d2fc9:
          if ((*(byte *)(lVar7 + 0x40) & 0xf) == 0xe) {
            cVar4 = FUN_1000c8d90(&puStack_38,plVar6,uVar11);
            if (cVar4 == '\0') {
              return 1;
            }
            if ((ulonglong)param_1[2] < param_1[1] + 1U) {
              lVar7 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x10);
              *param_1 = lVar7;
            }
            plVar1 = (longlong *)(*param_1 + param_1[1] * 0x10);
            *plVar1 = (longlong)puStack_38;
            plVar1[1] = uStack_30;
            param_1[1] = param_1[1] + 1;
            uVar10 = uStack_30;
            puVar12 = puStack_38;
          }
        }
        else if ((uVar10 <= *(ulonglong *)(*plVar6 + lVar8)) ||
                ((*(byte *)(lVar7 + 0x40) & 0xf) != 0xe)) {
          puVar12 = (undefined *)0xffffffffffffffff;
          puStack_38 = (undefined *)0xffffffffffffffff;
          goto code_r0x0001000d2fc9;
        }
        uVar11 = uVar11 + 1;
        lVar8 = lVar8 + 0x90;
        if ((ulonglong)plVar6[1] <= uVar11) {
          return 1;
        }
      } while( true );
    }
    break;
  default:
    if (under_debugger == '\0') {
      interr(0x43a);
      pcVar3 = (code *)swi(3);
      lVar8 = (*pcVar3)();
      return lVar8;
    }
    pcVar3 = (code *)swi(3);
    lVar8 = (*pcVar3)();
    return lVar8;
  }
  return 0;
}

