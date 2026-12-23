// requested: create_switch_xrefs
// resolved: create_switch_xrefs @ 100148210


void create_switch_xrefs(undefined8 param_1,uint *param_2)

{
  uint uVar1;
  undefined8 uVar2;
  code *pcVar3;
  int iVar4;
  int iVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined *puStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined4 uStack_20;
  
                    /* 0x148210  245  create_switch_xrefs */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (*(longlong *)(param_2 + 8) == -1) {
    if (under_debugger == '\0') {
      interr(0x5f);
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  if ((*param_2 & 0x4000) == 0) {
    puStack_38 = &UNK_10199ce40;
    uStack_30 = 0xffffffffffffffff;
    uStack_20 = 0x13;
    uStack_28 = uVar2;
    FUN_100144d50(uVar2,param_1,param_2,&puStack_38,1);
    if ((*param_2 & 0x20) != 0) {
      FUN_1000b05b0(uVar2,param_1,*(undefined8 *)(param_2 + 6),0x13);
    }
    uVar1 = *param_2;
    if (((uVar1 & 0x84000) != 0x4000) && ((uVar1 & 0x400180) == 0x400000)) {
      lVar6 = *(longlong *)(param_2 + 2);
      iVar5 = func_0x0001001457c0(param_2);
      uVar1 = (uint)((uVar1 & 0x20) != 0);
      iVar4 = -uVar1;
      if (iVar4 < (int)(uint)(ushort)param_2[1]) {
        lVar6 = iVar4 * iVar5 + lVar6;
        uVar7 = (ulonglong)((ushort)param_2[1] + uVar1);
        do {
          FUN_1000b05b0(uVar2,param_1,lVar6,0x13);
          lVar6 = lVar6 + iVar5;
          uVar7 = uVar7 - 1;
        } while (uVar7 != 0);
      }
    }
  }
  else {
    lVar6 = FUN_10004bce0(0x2a);
    if (lVar6 != 1) {
      FUN_10004a6a0(&UNK_10199cf48);
      pcVar3 = (code *)swi(3);
      (*pcVar3)();
      return;
    }
  }
  return;
}

