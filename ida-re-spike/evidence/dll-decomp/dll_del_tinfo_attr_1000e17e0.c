// requested: del_tinfo_attr
// resolved: del_tinfo_attr @ 1000e17e0


undefined8 del_tinfo_attr(ulonglong *param_1,longlong param_2,char param_3)

{
  ulonglong uVar1;
  longlong *plVar2;
  code *pcVar3;
  bool bVar4;
  char cVar5;
  longlong lVar6;
  ulonglong *puVar7;
  longlong lVar8;
  undefined8 uVar9;
  longlong lVar10;
  longlong *plVar11;
  ulonglong auStackX_18 [2];
  
                    /* 0xe17e0  309  del_tinfo_attr */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (1 < *(ulonglong *)(param_2 + 8)) {
    uVar9 = *(undefined8 *)(*plVar2 + 0x700);
    uVar1 = *param_1;
    if (0xff < uVar1) {
      auStackX_18[0] = uVar1;
      lVar6 = FUN_1000d2390(uVar9,uVar1);
      puVar7 = (ulonglong *)FUN_1000d2390(uVar9,uVar1);
      if (((*(byte *)((longlong)puVar7 + 0x44) & 0x70) == 0x70) && (0xff < *puVar7)) {
        FUN_1000d2390(uVar9);
      }
      if (lVar6 != 0) {
        bVar4 = false;
        plVar11 = *(longlong **)(lVar6 + 0x28);
        if (plVar11 != (longlong *)0x0) {
          do {
            lVar10 = plVar11[1] * 0x30 + *plVar11;
            lVar8 = FUN_1000c42e0(*plVar11,lVar10,param_2);
            if ((lVar8 == lVar10) || (cVar5 = FUN_100058200(lVar8,param_2), cVar5 != '\0')) {
              if (!bVar4) {
                return 0;
              }
              break;
            }
            if ((param_3 == '\0') &&
               ((bVar4 || ((*(longlong *)(lVar6 + 0x20) == 0 &&
                           ((*(byte *)(lVar6 + 0x44) & 0x70) != 0x70)))))) {
              FUN_1000d01c0(plVar11,lVar8);
              if (plVar11[1] == 0) {
                FUN_1000c53f0(plVar11);
                func_0x0001003afc60(plVar11);
                *(undefined8 *)(lVar6 + 0x28) = 0;
                if (((*(longlong *)(lVar6 + 0x20) == 0) && (((byte)auStackX_18[0] & 0xf) < 10)) &&
                   (*(char *)(lVar6 + 0x47) == '\0')) {
                  auStackX_18[0] = auStackX_18[0] & 0xff;
                  func_0x00010002e9f0(param_1,auStackX_18);
                }
              }
              return 1;
            }
            lVar6 = FUN_1000cd900(*plVar2,param_1,2);
            if (lVar6 == 0) {
              return 0;
            }
            bVar4 = true;
            param_3 = '\0';
            plVar11 = *(longlong **)(lVar6 + 0x28);
          } while (plVar11 != (longlong *)0x0);
          if (under_debugger == '\0') {
            interr(0x54f);
            pcVar3 = (code *)swi(3);
            uVar9 = (*pcVar3)();
            return uVar9;
          }
          pcVar3 = (code *)swi(3);
          uVar9 = (*pcVar3)();
          return uVar9;
        }
      }
    }
  }
  return 0;
}

