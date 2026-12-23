// requested: rebase_program
// resolved: rebase_program @ 100212110


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 rebase_program(ulonglong param_1,undefined4 param_2)

{
  longlong lVar1;
  longlong *plVar2;
  char cVar3;
  int iVar4;
  undefined4 uVar5;
  longlong lVar6;
  ulonglong uVar7;
  longlong alStack_40 [3];
  char cStack_28;
  undefined1 uStack_27;
  char acStack_26 [14];
  
                    /* 0x212110  1505  rebase_program */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar5 = 0;
  if ((param_1 & 1) == 0) {
    uVar7 = -param_1;
    if ((longlong)-param_1 < 0) {
      uVar7 = param_1;
    }
    if (*(ulonglong *)(plVar2[3] + 0x10) < uVar7) {
      uVar5 = 0xfffffff5;
    }
    else if (param_1 == 0) {
      uVar5 = 0;
    }
    else {
      cVar3 = FUN_100081cf0(plVar2);
      if (cVar3 == '\0') {
        alStack_40[0] = 0;
        alStack_40[1] = 0;
        alStack_40[2] = 0;
        cStack_28 = '\x01';
        uStack_27 = (undefined1)plVar2[0x133];
        acStack_26[0] = '\0';
        *(undefined1 *)(plVar2 + 0x133) = 1;
        *(int *)(plVar2 + 0x54) = (int)plVar2[0x54] + 1;
        FUN_1002b06b0(plVar2);
        FUN_10021a2c0(*plVar2);
        iVar4 = func_0x00010013ae90(plVar2 + 0xa7);
        if (iVar4 != 0) {
          uVar5 = FUN_10020f4e0(plVar2,param_1,param_2,acStack_26,alStack_40,0);
        }
        (*_callui)(1);
        if (cStack_28 != '\0') {
          if (0 < (int)plVar2[0x54]) {
            *(int *)(plVar2 + 0x54) = (int)plVar2[0x54] + -1;
          }
          invalidate_dbgmem_config();
        }
        FUN_1001118e0(*plVar2,alStack_40);
        *(undefined1 *)(plVar2 + 0x133) = uStack_27;
        FUN_10006c370(0x1f,alStack_40);
        if (acStack_26[0] != '\0') {
          (*_callui)(0x18,10,0,&callui);
        }
        if (alStack_40[0] != 0) {
          alStack_40[1] = 0;
          qfree();
        }
      }
      else {
        FUN_10020faf0(plVar2,0,param_1,0xffffffffffffffff);
        lVar1 = *plVar2;
        lVar6 = FUN_1001da070(lVar1,0x5d);
        if (lVar6 != -1) {
          FUN_1001dea50(lVar1,0x5d,
                        *(ulonglong *)(*(longlong *)(*(longlong *)(lVar1 + 0x668) + 0x18) + 0x10) &
                        lVar6 + param_1);
        }
        uVar5 = 0;
      }
    }
  }
  else {
    uVar5 = 0xfffffffa;
  }
  return uVar5;
}

