// requested: decode_insn
// resolved: decode_insn @ 1000bd780


/* WARNING: Removing unreachable block (ram,0x0001000b5d45) */
/* WARNING: Removing unreachable block (ram,0x0001000b5ec2) */

ulonglong decode_insn(longlong *param_1,longlong param_2)

{
  undefined8 *puVar1;
  code *pcVar2;
  byte bVar3;
  char cVar4;
  uint uVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  ushort *puStackX_18;
  longlong *plStack_68;
  longlong *plStack_60;
  longlong *plStack_58;
  longlong *plStack_50;
  
                    /* 0xbd780  270  decode_insn */
  if (param_1 == (longlong *)0x0) {
    if (under_debugger == '\0') {
      interr(0x57e);
      pcVar2 = (code *)swi(3);
      uVar10 = (*pcVar2)();
      return uVar10;
    }
    pcVar2 = (code *)swi(3);
    uVar10 = (*pcVar2)();
    return uVar10;
  }
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_2 == -1) {
    return 0;
  }
  if (param_1[2] == param_2) {
    return (ulonglong)*(ushort *)((longlong)param_1 + 0x1a);
  }
  lVar7 = FUN_10013ab00(puVar1 + 0xa7,param_2);
  if (lVar7 == 0) {
    return 0;
  }
  uVar5 = func_0x00010007c440(param_2);
  if ((uVar5 >> 0x1c & 1) != 0) {
    iVar6 = func_0x0001000eec40(puVar1);
    if (iVar6 != 0) {
      return 0;
    }
    clr_abits(param_2,0x10000000);
  }
  puStackX_18 = (ushort *)((longlong)param_1 + 0x22);
  lVar8 = func_0x0001000844f0(lVar7);
  uVar11 = lVar8 * 0x10;
  uVar10 = *(ulonglong *)(puVar1[3] + 0x10);
  func_0x0001015f0dcc(param_1,0,0x168);
  param_1[2] = param_2;
  *param_1 = lVar8;
  *(undefined1 *)((longlong)param_1 + 0x2c) = 8;
  *(undefined1 *)((longlong)param_1 + 0x54) = 8;
  uVar9 = uVar11;
  if (uVar11 == uVar10) {
    uVar9 = 0xffffffffffffffff;
  }
  *(undefined1 *)((longlong)param_1 + 0x7c) = 8;
  *(undefined1 *)((longlong)param_1 + 0xa4) = 8;
  *(undefined1 *)((longlong)param_1 + 0xcc) = 8;
  *(undefined1 *)((longlong)param_1 + 0xf4) = 8;
  uVar10 = uVar10 & uVar11;
  if (uVar9 == 0xffffffffffffffff) {
    uVar10 = uVar11;
  }
  *(undefined1 *)((longlong)param_1 + 0x11c) = 8;
  *(undefined1 *)((longlong)param_1 + 0x144) = 8;
  *(undefined1 *)(param_1 + 10) = 1;
  *(undefined1 *)(param_1 + 0xf) = 2;
  *(undefined1 *)(param_1 + 0x14) = 3;
  param_1[1] = param_2 - uVar10;
  *(undefined1 *)(param_1 + 0x19) = 4;
  *(undefined1 *)(param_1 + 0x1e) = 5;
  *(undefined1 *)(param_1 + 0x23) = 6;
  *(undefined1 *)(param_1 + 0x28) = 7;
  if (*(char *)(lVar7 + 0x2b) == '\x02') {
    *puStackX_18 = *(ushort *)((longlong)param_1 + 0x22) | 4;
  }
  plStack_50 = param_1 + 0x28;
  plStack_58 = param_1 + 0x23;
  plStack_60 = param_1 + 0x1e;
  plStack_68 = param_1 + 0x19;
  bVar3 = FUN_1001da070(*puVar1,9);
  if ((bVar3 != 0) && (cVar4 = func_0x000100084740(*(undefined1 *)(lVar7 + 0xb8)), cVar4 != '\0')) {
    *(undefined2 *)(param_1 + 3) = *(undefined2 *)(puVar1[2] + 0x84);
    *(ushort *)((longlong)param_1 + 0x1a) = (ushort)bVar3;
    return (ulonglong)bVar3;
  }
  cVar4 = FUN_100070960(puVar1,param_2);
  if (cVar4 == '\0') {
code_r0x0001000b6022:
    *(undefined4 *)(param_1 + 3) = 0;
    uVar10 = 0;
  }
  else {
    param_1[2] = param_2;
    uVar5 = FUN_10004bce0(10,param_1);
    *(undefined1 *)(param_1 + 5) = 0;
    *(undefined1 *)(param_1 + 10) = 1;
    *(undefined1 *)(param_1 + 0xf) = 2;
    *(undefined1 *)(param_1 + 0x14) = 3;
    *(undefined1 *)plStack_68 = 4;
    *(undefined1 *)plStack_60 = 5;
    *(undefined1 *)plStack_58 = 6;
    *(undefined1 *)plStack_50 = 7;
    if ((int)uVar5 < 1) {
      if (uVar5 == 0) {
        *(undefined4 *)(param_1 + 3) = 0;
      }
    }
    else {
      lVar8 = 0x100000000;
      if (*(int *)(puVar1[3] + 0x18) == 8) {
        lVar8 = -1;
      }
      if (((ulonglong)(lVar8 - param_2) < (ulonglong)(longlong)(int)uVar5) ||
         (*(ulonglong *)(lVar7 + 8) < (ulonglong)((int)uVar5 + param_2))) goto code_r0x0001000b6022;
    }
    uVar10 = (ulonglong)uVar5;
  }
  return uVar10;
}

