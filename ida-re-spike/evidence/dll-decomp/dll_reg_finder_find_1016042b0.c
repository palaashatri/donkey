// requested: reg_finder_find
// resolved: reg_finder_find @ 1016042b0


void reg_finder_find(longlong param_1,longlong param_2,undefined8 param_3,undefined8 param_4,
                    undefined4 param_5,undefined4 param_6,undefined8 param_7)

{
  undefined4 uVar1;
  int iVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  longlong lVar5;
  code *pcVar6;
  undefined8 uStack_58;
  undefined8 uStack_50;
  longlong alStack_48 [3];
  undefined1 uStack_30;
  
                    /* 0x16042b0  1523  reg_finder_find */
  uVar3 = *(undefined8 *)(param_1 + 0x18);
  uVar4 = *(undefined8 *)(param_1 + 0x20);
  uVar1 = *(undefined4 *)(param_1 + 0x2c);
  iVar2 = *(int *)(param_1 + 0x30);
  lVar5 = *(longlong *)(param_1 + 0x38);
  uStack_58 = param_3;
  uStack_50 = param_4;
  FUN_1015ffe90(param_1,alStack_48,&uStack_58,param_5,param_6,param_7);
  *(undefined8 *)(param_1 + 0x18) = uVar3;
  *(undefined8 *)(param_1 + 0x20) = uVar4;
  *(undefined4 *)(param_1 + 0x2c) = uVar1;
  if (*(int *)(param_1 + 0x30) == iVar2) {
    if (lVar5 == 0) {
      *(undefined8 *)(param_1 + 0x38) = 0;
    }
    FUN_1000a6130(param_2,alStack_48);
    *(undefined1 *)(param_2 + 0x18) = uStack_30;
    if (alStack_48[0] != 0) {
      alStack_48[1] = 0;
      qfree();
    }
    return;
  }
  if (under_debugger == '\0') {
    interr(0xcd2);
    pcVar6 = (code *)swi(3);
    (*pcVar6)();
    return;
  }
  pcVar6 = (code *)swi(3);
  (*pcVar6)();
  return;
}

