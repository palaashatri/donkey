// requested: create_zip_linput
// resolved: create_zip_linput @ 1003cb1d0


undefined4 *
create_zip_linput(longlong param_1,longlong param_2,undefined4 param_3,undefined8 param_4)

{
  code *pcVar1;
  int iVar2;
  undefined4 *puVar3;
  longlong *plVar4;
  undefined8 unaff_RDI;
  
                    /* 0x3cb1d0  250  create_zip_linput */
  plVar4 = (longlong *)FUN_1015ef998(0x8098);
  if (plVar4 != (longlong *)0x0) {
    *(undefined4 *)(plVar4 + 3) = param_3;
    plVar4[4] = param_1;
    *plVar4 = (longlong)&UNK_1019c8bd8;
    plVar4[5] = 0;
    plVar4[6] = param_2;
    *(undefined2 *)(plVar4 + 0x1012) = 1;
    plVar4[1] = 0;
    *(undefined4 *)(plVar4 + 2) = 0;
    *(undefined1 *)(plVar4 + 0x12) = 0;
    plVar4[8] = 0;
    plVar4[9] = 0;
    plVar4[10] = 0;
    plVar4[0xb] = 0;
    plVar4[0xc] = 0;
    plVar4[0xd] = 0;
    plVar4[0xe] = 0;
    plVar4[0xf] = 0;
    plVar4[0x10] = 0;
    plVar4[0x11] = 0;
    plVar4[7] = (longlong)(plVar4 + 0x12);
    iVar2 = func_0x000101617770(plVar4 + 7,&UNK_1019c8ac0,0x58);
    if (iVar2 != 0) {
      if (under_debugger == '\0') {
        interr(0xc0);
        pcVar1 = (code *)swi(3);
        puVar3 = (undefined4 *)(*pcVar1)();
        return puVar3;
      }
      pcVar1 = (code *)swi(3);
      puVar3 = (undefined4 *)(*pcVar1)();
      return puVar3;
    }
  }
  if (plVar4 != (longlong *)0x0) {
    if ((-1 < plVar4[1]) && (-1 < (int)plVar4[2])) {
      puVar3 = (undefined4 *)FUN_1015ef998(0x38);
      if (puVar3 == (undefined4 *)0x0) {
        puVar3 = (undefined4 *)0x0;
      }
      else {
        *puVar3 = 4;
      }
      *(longlong **)(puVar3 + 2) = plVar4;
      FUN_1003be200(puVar3);
      return puVar3;
    }
    (**(code **)(*plVar4 + 8))(plVar4,1,*(code **)(*plVar4 + 8),param_4,unaff_RDI);
  }
  return (undefined4 *)0x0;
}

