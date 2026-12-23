// requested: del_cref
// resolved: del_cref @ 1000b4b30


ulonglong del_cref(longlong param_1,ulonglong param_2,byte param_3)

{
  char cVar1;
  undefined8 *puVar2;
  byte bVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong *plVar6;
  longlong *plVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  uint uVar10;
  bool bVar11;
  undefined8 uStack_38;
  undefined1 uStack_30;
  longlong *plStack_28;
  longlong *plStack_20;
  
                    /* 0xb4b30  277  del_cref */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  bVar3 = param_3 & 1;
  uVar5 = FUN_10004bce0(0x41,param_1,param_2,bVar3);
  if ((longlong)uVar5 < 0) goto code_r0x0001000b201a;
  if (pcRam0000000101fddab8 != (code *)0x0) {
    (*pcRam0000000101fddab8)(param_2,1);
  }
  bVar11 = false;
  uVar5 = FUN_10006dd90(puVar2,param_1);
  if ((param_2 == uVar5) && ((param_3 & 6) != 4)) {
    if (param_1 == puVar2[0xe0]) {
      *(undefined1 *)(puVar2 + 0xe3) = 0;
    }
    uVar5 = FUN_1000672b0(puVar2,param_2,0x10000);
    bVar11 = bVar3 != 0;
    if ((param_3 & 6) != 2) goto code_r0x0001000b1e44;
code_r0x0001000b1f2d:
    if (!bVar11) goto code_r0x0001000b201a;
  }
  else {
code_r0x0001000b1e44:
    if (param_1 == puVar2[0xe0]) {
      plStack_20 = (longlong *)puVar2[0xe1];
      plVar6 = (longlong *)plStack_20[1];
      cVar1 = *(char *)((longlong)plVar6 + 0x19);
      plStack_28 = plStack_20;
      plVar7 = plVar6;
      while (cVar1 == '\0') {
        if ((ulonglong)plVar7[4] < param_2) {
          plVar7 = plVar7 + 2;
        }
        else {
          if ((*(char *)((longlong)plStack_20 + 0x19) != '\0') && (param_2 < (ulonglong)plVar7[4]))
          {
            plStack_20 = plVar7;
          }
          plStack_28 = plVar7;
        }
        plVar7 = (longlong *)*plVar7;
        cVar1 = *(char *)((longlong)plVar7 + 0x19);
      }
      if (*(char *)((longlong)plStack_20 + 0x19) == '\0') {
        plVar6 = (longlong *)*plStack_20;
      }
      cVar1 = *(char *)((longlong)plVar6 + 0x19);
      while (cVar1 == '\0') {
        if (param_2 < (ulonglong)plVar6[4]) {
          plVar7 = (longlong *)*plVar6;
          plStack_20 = plVar6;
        }
        else {
          plVar7 = (longlong *)plVar6[2];
        }
        plVar6 = plVar7;
        cVar1 = *(char *)((longlong)plVar7 + 0x19);
      }
      FUN_1000ab4d0(puVar2 + 0xe1,&plStack_28);
    }
    FUN_1000acb10(puVar2,param_1,param_2,0);
    uVar8 = FUN_10006ac40(puVar2,param_1);
    uVar9 = FUN_10006ac40(puVar2,param_2);
    func_0x000100364590(uVar8,uVar9,0x78);
    uVar5 = func_0x000100364590(uVar9,uVar8,0x58);
    if ((char)uVar5 == '\0') goto code_r0x0001000b1f2d;
  }
  uStack_38 = 0xffffffffffffffff;
  uStack_30 = 0;
  uVar5 = FUN_1000b2c10(puVar2,&uStack_38,param_2);
  if ((char)uVar5 == '\0') {
    uVar5 = FUN_1000ad020(puVar2,&uStack_38,param_2);
    if ((char)uVar5 == '\0') {
      uVar5 = FUN_1000673e0(puVar2,param_2);
    }
    if ((((bVar3 != 0) && (uVar5 = FUN_10006d8f0(puVar2,param_2,4), (uVar5 >> 0x10 & 1) == 0)) &&
        ((uVar10 = (uint)uVar5 & 0x600, uVar10 != 0x600 || ((uVar5 >> 0x1c & 1) == 0)))) &&
       ((uVar4 = func_0x00010007c440(param_2), (uVar4 >> 0x1d & 1) == 0 ||
        (uVar5 = FUN_1002aa620(*puVar2,param_2,10), (char)uVar5 == '\0')))) {
      if (uVar10 == 0x600) {
        FUN_1000edaf0(puVar2,param_2,param_2 + 1,10);
        return 1;
      }
      uVar5 = FUN_1000ef5d0(puVar2,param_2,0x1e);
      if (uVar5 != param_2) {
        FUN_1000ed680(param_2);
      }
      return 1;
    }
  }
code_r0x0001000b201a:
  return uVar5 & 0xffffffffffffff00;
}

