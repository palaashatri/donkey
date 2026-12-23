// requested: deserialize_insn
// resolved: deserialize_insn @ 1003cd290


void deserialize_insn(longlong *param_1,longlong *param_2)

{
  undefined2 uVar1;
  undefined4 uVar2;
  longlong lVar3;
  undefined1 *puVar4;
  undefined1 uVar5;
  int iVar6;
  undefined1 *puVar7;
  
                    /* 0x3cd290  327  deserialize_insn */
  lVar3 = unpack_dq(param_2,param_2[1]);
  *param_1 = lVar3 + -1;
  lVar3 = unpack_dq(param_2,param_2[1]);
  param_1[1] = lVar3 + -1;
  lVar3 = unpack_dq(param_2,param_2[1]);
  param_1[2] = lVar3 + -1;
  uVar1 = unpack_dw(param_2,param_2[1]);
  *(undefined2 *)(param_1 + 3) = uVar1;
  uVar1 = unpack_dw(param_2,param_2[1]);
  *(undefined2 *)((longlong)param_1 + 0x1a) = uVar1;
  uVar2 = unpack_dd(param_2);
  *(undefined4 *)((longlong)param_1 + 0x1c) = uVar2;
  uVar5 = 0;
  puVar7 = (undefined1 *)*param_2;
  if (puVar7 < (undefined1 *)param_2[1]) {
    uVar5 = *puVar7;
    puVar7 = puVar7 + 1;
  }
  *param_2 = (longlong)puVar7;
  *(undefined1 *)(param_1 + 4) = uVar5;
  uVar5 = 0;
  puVar7 = (undefined1 *)*param_2;
  if (puVar7 < (undefined1 *)param_2[1]) {
    uVar5 = *puVar7;
    puVar7 = puVar7 + 1;
  }
  *param_2 = (longlong)puVar7;
  *(undefined1 *)((longlong)param_1 + 0x21) = uVar5;
  uVar1 = unpack_dw(param_2);
  iVar6 = 0;
  *(undefined2 *)((longlong)param_1 + 0x22) = uVar1;
  puVar7 = (undefined1 *)((longlong)param_1 + 0x29);
  do {
    puVar7[-1] = (char)iVar6;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    *puVar7 = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[1] = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[2] = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[3] = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[4] = uVar5;
    uVar1 = unpack_dw(param_2,param_2[1]);
    *(undefined2 *)(puVar7 + 5) = uVar1;
    lVar3 = unpack_dq(param_2,param_2[1]);
    *(longlong *)(puVar7 + 7) = lVar3 + -1;
    lVar3 = unpack_dq(param_2,param_2[1]);
    *(longlong *)(puVar7 + 0xf) = lVar3 + -1;
    lVar3 = unpack_dq(param_2);
    uVar5 = 0;
    *(longlong *)(puVar7 + 0x17) = lVar3 + -1;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[0x1f] = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[0x20] = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    *param_2 = (longlong)puVar4;
    puVar7[0x21] = uVar5;
    uVar5 = 0;
    puVar4 = (undefined1 *)*param_2;
    if (puVar4 < (undefined1 *)param_2[1]) {
      uVar5 = *puVar4;
      puVar4 = puVar4 + 1;
    }
    iVar6 = iVar6 + 1;
    *param_2 = (longlong)puVar4;
    puVar7[0x22] = uVar5;
    puVar7 = puVar7 + 0x28;
  } while (iVar6 < 8);
  return;
}

