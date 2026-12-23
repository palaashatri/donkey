// requested: set_purged
// resolved: set_purged @ 100257200


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_purged(longlong param_1,int param_2,char param_3)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong *plVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  undefined1 auStack_78 [32];
  undefined4 uStack_58;
  longlong lStack_48;
  longlong alStack_40 [3];
  ulonglong uStack_28;
  
                    /* 0x257200  1670  set_purged */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  if ((((*(uint *)(*(longlong *)(lVar1 + 0x10) + 8) & 0x2000000) == 0) ||
      (lVar4 = FUN_10013ab00(lVar1 + 0x538), lVar4 == 0)) || (*(char *)(lVar4 + 0x2b) == '\x02'))
  goto code_r0x0001002565c8;
  uVar5 = FUN_10006d8f0(lVar1,param_1,4);
  if ((uVar5 >> 0x1c & 1) == 0 || ((uint)uVar5 & 0x600) != 0x600) {
    lVar4 = FUN_10006dcb0(lVar1,param_1);
    if (((param_3 == '\0') && (lVar4 != -1)) || (lVar4 == param_2)) goto code_r0x0001002565c8;
    if (param_2 == -1) {
      uVar7 = ea2node(param_1);
      func_0x000100364590(uVar7,0xf,0x41);
    }
    else {
      lStack_48 = (longlong)param_2 + 1;
      uVar7 = ea2node(param_1);
      uStack_58 = 0x41;
      netnode_supset(uVar7,0xf,&lStack_48,8);
    }
  }
  else {
    plVar6 = (longlong *)FUN_10021b5c0();
    if ((plVar6 == (longlong *)0x0) || (*plVar6 != param_1)) goto code_r0x0001002565c8;
    uVar5 = plVar6[2];
    if (((uVar5 & 0x4000) != 0) && (param_3 == '\0')) goto code_r0x0001002565c8;
    iVar3 = 0;
    if (param_2 != -1) {
      iVar3 = param_2;
    }
    if (plVar6[6] == (longlong)iVar3) {
      if ((uVar5 & 0x4000) == 0) {
        if (param_2 == -1) goto code_r0x0001002565c8;
      }
      else if (param_2 != -1) goto code_r0x0001002565c8;
    }
    plVar6[6] = (longlong)iVar3;
    uVar8 = uVar5 | 0x4000;
    if (param_2 == -1) {
      uVar8 = uVar5 & 0xffffffffffffbfff;
    }
    plVar6[2] = uVar8;
    FUN_1002220a0(lVar1,plVar6,0);
  }
  cVar2 = xrefblk_t_first_to(alStack_40,param_1,1);
  while (cVar2 != '\0') {
    FUN_10021c1e0(lVar1,alStack_40[0]);
    FUN_1000edaf0(lVar1,alStack_40[0],alStack_40[0] + 1,0x28);
    cVar2 = func_0x0001000b56b0(alStack_40);
  }
code_r0x0001002565c8:
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

