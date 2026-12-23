// requested: add_segm
// resolved: add_segm @ 10020e9c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void add_segm(ulonglong param_1,ulonglong param_2,ulonglong param_3,undefined8 param_4,
             longlong param_5,undefined4 param_6)

{
  uint *puVar1;
  longlong *plVar2;
  char cVar3;
  int iVar4;
  ulonglong uVar5;
  undefined1 auStack_148 [32];
  undefined8 uStack_128;
  ulonglong uStack_118;
  ulonglong uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined1 uStack_f0;
  undefined1 uStack_ef;
  undefined1 uStack_ee;
  byte bStack_ed;
  undefined2 uStack_ec;
  ulonglong uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined1 uStack_60;
  undefined4 uStack_5c;
  ulonglong uStack_58;
  
                    /* 0x20e9c0  25  add_segm */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_148;
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if ((param_2 != 0xffffffffffffffff) && (param_3 < param_2)) {
    iVar4 = *(int *)(plVar2[3] + 0x18) * 2;
    uStack_128 = param_3;
    FUN_100052510(0x505,iVar4,param_2,iVar4);
    goto code_r0x00010020eb4f;
  }
  uStack_108 = 0;
  uStack_100 = 0;
  uStack_f8 = 0;
  uStack_ee = 0;
  uStack_ec = 0;
  uStack_60 = 0;
  uStack_5c = 0xffffffff;
  uStack_e0 = _UNK_10198f990;
  uStack_d8 = _UNK_10198f998;
  uStack_d0 = _UNK_10198f990;
  uStack_c8 = _UNK_10198f998;
  uStack_c0 = _UNK_10198f990;
  uStack_b8 = _UNK_10198f998;
  uStack_b0 = _UNK_10198f990;
  uStack_a8 = _UNK_10198f998;
  uStack_a0 = _UNK_10198f990;
  uStack_98 = _UNK_10198f998;
  uStack_90 = _UNK_10198f990;
  uStack_88 = _UNK_10198f998;
  uStack_80 = _UNK_10198f990;
  uStack_78 = _UNK_10198f998;
  uStack_70 = _UNK_10198f990;
  uStack_68 = _UNK_10198f998;
  if ((param_1 != (param_1 & 0xffff)) && (*(int *)(plVar2[2] + 4) == 0)) {
    uVar5 = FUN_100080990(plVar2);
    FUN_1000836b0(plVar2,uVar5,param_1);
    param_1 = uVar5;
  }
  uStack_f0 = 1;
  uStack_118 = param_2;
  uStack_110 = param_3;
  uStack_e8 = param_1;
  if (param_5 == 0) {
code_r0x00010020eaf4:
    uStack_ef = 2;
  }
  else {
    iVar4 = func_0x0001015f0e32(param_5,&UNK_1019acd68);
    uStack_ef = 5;
    if (iVar4 != 0) goto code_r0x00010020eaf4;
  }
  puVar1 = (uint *)(*plVar2 + 0x388);
  cVar3 = FUN_1001da1c0(*plVar2,3,4);
  if ((cVar3 == '\0') || ((*puVar1 & 0x10000000) == 0)) {
    bStack_ed = (byte)(*puVar1 >> 2) & 1;
  }
  else {
    bStack_ed = 2;
  }
  uStack_128 = CONCAT44(uStack_128._4_4_,param_6) | 1;
  FUN_10020c1b0(plVar2,&uStack_118,param_4,param_5);
code_r0x00010020eb4f:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_148);
  return;
}

