// requested: get_tinfo_tid
// resolved: get_tinfo_tid @ 1000e1ec0


undefined8 get_tinfo_tid(ulonglong *param_1,char param_2)

{
  longlong lVar1;
  code *pcVar2;
  longlong lVar3;
  char cVar4;
  uint uVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  ulonglong *puVar8;
  longlong lVar9;
  undefined8 uVar10;
  char cVar11;
  ulonglong uStack_48;
  longlong lStack_40;
  ulonglong uStack_38;
  undefined2 uStack_30;
  
                    /* 0xe1ec0  823  get_tinfo_tid */
  lVar3 = lRam0000000101fddb40;
  uVar6 = get_merge_state();
  cVar11 = '\0';
  if ((uVar6 & 2) == 0) {
    cVar11 = param_2;
  }
  if (*param_1 < 0x100) {
    return 0xffffffffffffffff;
  }
  uVar10 = *(undefined8 *)(lVar3 + 0x700);
  puVar7 = (ulonglong *)FUN_1000d2390(uVar10);
  if ((*(byte *)((longlong)puVar7 + 0x44) & 0x70) == 0x70) {
    if (*puVar7 < 0x100) {
      return 0xffffffffffffffff;
    }
    puVar7 = (ulonglong *)FUN_1000d2390(uVar10);
  }
  if (puVar7 == (ulonglong *)0x0) {
    return 0xffffffffffffffff;
  }
  if (((*(ushort *)((longlong)puVar7 + 0x44) & 0x4000) != 0) && (puVar7[2] != 0xffffffffffffffff)) {
    return 0xffffffffffffffff;
  }
  if (puVar7[4] == 0) {
    if (cVar11 == '\0') {
      return 0xffffffffffffffff;
    }
    cVar4 = FUN_100281a70(*(undefined8 *)(lVar3 + 0x668),param_1,0);
    if (cVar4 == '\0') {
      return 0xffffffffffffffff;
    }
    puVar7 = (ulonglong *)FUN_1000d1320(*(undefined8 *)(lVar3 + 0x700),*param_1);
    if (puVar7 == (ulonglong *)0x0) {
      return 0xffffffffffffffff;
    }
  }
  else if (cVar11 == '\0') goto code_r0x0001000e2138;
  if (((char)*(ushort *)((longlong)puVar7 + 0x44) < '\0') &&
     ((*(ushort *)((longlong)puVar7 + 0x44) & 8) == 0)) {
    uVar5 = FUN_10027a0e0(*(undefined8 *)(lVar3 + 0x668),0,*(undefined8 *)puVar7[4],
                          ((undefined8 *)puVar7[4])[1]);
    if (uVar5 == 0) {
      return 0xffffffffffffffff;
    }
    puVar8 = (ulonglong *)FUN_1000d2390(*(undefined8 *)(lVar3 + 0x700),*param_1);
    if (puVar7 != puVar8) {
      param_1 = &uStack_48;
      uStack_48 = *puVar8;
    }
    lVar9 = *(longlong *)(lVar3 + 0x700);
    lVar1 = *(longlong *)(*(longlong *)(lVar3 + 0x668) + 8);
    cVar4 = FUN_1000c8070(lVar9,lVar1,uVar5,*param_1 >> 9);
    if (cVar4 == '\0') {
      uStack_38 = (ulonglong)uVar5;
      uStack_30 = 0x101;
      if (lVar1 == 0) {
        lStack_40 = get_idati();
      }
      else {
        lStack_40 = lVar1;
      }
      FUN_1000cdb20(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,0x3d,0xbd,&lStack_40);
      if (*param_1 < 0x100) {
        puVar7 = (ulonglong *)0x0;
      }
      else {
        uVar10 = *(undefined8 *)(lVar3 + 0x700);
        puVar7 = (ulonglong *)FUN_1000d2390(uVar10);
        if ((*(byte *)((longlong)puVar7 + 0x44) & 0x70) == 0x70) {
          if (*puVar7 < 0x100) {
            puVar7 = (ulonglong *)0x0;
          }
          else {
            puVar7 = (ulonglong *)FUN_1000d2390(uVar10);
          }
        }
      }
    }
    else {
      lStack_40 = *(longlong *)puVar7[4];
      uStack_38 = ((longlong *)puVar7[4])[1];
      lVar9 = FUN_1000d0010(lVar9 + 8,&lStack_40);
      if (lVar9 == 0) {
        if (under_debugger == '\0') {
          interr(0xd21);
          pcVar2 = (code *)swi(3);
          uVar10 = (*pcVar2)();
          return uVar10;
        }
        pcVar2 = (code *)swi(3);
        uVar10 = (*pcVar2)();
        return uVar10;
      }
      func_0x0001003afc60(*(undefined8 *)(puVar7[4] + 8));
      *(ushort *)((longlong)puVar7 + 0x44) = *(ushort *)((longlong)puVar7 + 0x44) | 8;
      *(undefined8 *)puVar7[4] = *(undefined8 *)(*(longlong *)(lVar3 + 0x668) + 8);
      *(uint *)(puVar7[4] + 8) = uVar5;
    }
    if (puVar7 == (ulonglong *)0x0) {
      return 0xffffffffffffffff;
    }
  }
code_r0x0001000e2138:
  if ((*(byte *)((longlong)puVar7 + 0x44) & 8) == 0) {
    uVar10 = FUN_1001f8810(*(undefined8 *)(lVar3 + 0x668),*(undefined8 *)puVar7[4],
                           ((undefined8 *)puVar7[4])[1]);
    return uVar10;
  }
  if (cVar11 != '\0') {
    FUN_1000dd3c0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,0x12,2,0,0,0);
    puVar7 = (ulonglong *)FUN_1000d1320(*(undefined8 *)(lVar3 + 0x700),*param_1);
    if (puVar7 == (ulonglong *)0x0) {
      return 0xffffffffffffffff;
    }
  }
  uVar10 = FUN_1001f88c0(*(undefined8 *)(lVar3 + 0x668),*(undefined8 *)puVar7[4],
                         *(undefined4 *)((undefined8 *)puVar7[4] + 1));
  return uVar10;
}

