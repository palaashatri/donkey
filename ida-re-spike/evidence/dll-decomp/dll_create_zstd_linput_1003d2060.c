// requested: create_zstd_linput
// resolved: create_zstd_linput @ 1003d2060


undefined4 *
create_zstd_linput(longlong param_1,longlong param_2,undefined4 param_3,undefined8 param_4)

{
  code *pcVar1;
  undefined4 *puVar2;
  longlong *plVar3;
  longlong lVar4;
  undefined8 unaff_RDI;
  
                    /* 0x3d2060  251  create_zstd_linput */
  plVar3 = (longlong *)FUN_1015ef998();
  if (plVar3 == (longlong *)0x0) {
    plVar3 = (longlong *)0x0;
  }
  else {
    *(undefined4 *)(plVar3 + 3) = param_3;
    plVar3[4] = param_1;
    *plVar3 = (longlong)&UNK_1019c8fe0;
    plVar3[5] = 0;
    plVar3[6] = param_2;
    *(undefined1 *)(plVar3 + 0x100b) = 0;
    plVar3[1] = 0;
    *(undefined4 *)(plVar3 + 2) = 0;
    plVar3[0x1008] = (longlong)(plVar3 + 8);
    plVar3[0x1009] = 0;
    plVar3[0x100a] = 0;
    lVar4 = FUN_1004343d0();
    plVar3[7] = lVar4;
    if (lVar4 == 0) {
      if (under_debugger == '\0') {
        interr(0xd4a);
        pcVar1 = (code *)swi(3);
        puVar2 = (undefined4 *)(*pcVar1)();
        return puVar2;
      }
      pcVar1 = (code *)swi(3);
      puVar2 = (undefined4 *)(*pcVar1)();
      return puVar2;
    }
  }
  if (plVar3 != (longlong *)0x0) {
    if ((-1 < plVar3[1]) && (-1 < (int)plVar3[2])) {
      puVar2 = (undefined4 *)FUN_1015ef998(0x38);
      if (puVar2 == (undefined4 *)0x0) {
        puVar2 = (undefined4 *)0x0;
      }
      else {
        *puVar2 = 4;
      }
      *(longlong **)(puVar2 + 2) = plVar3;
      FUN_1003be200(puVar2);
      return puVar2;
    }
    (**(code **)(*plVar3 + 8))(plVar3,1,*(code **)(*plVar3 + 8),param_4,unaff_RDI);
  }
  return (undefined4 *)0x0;
}

