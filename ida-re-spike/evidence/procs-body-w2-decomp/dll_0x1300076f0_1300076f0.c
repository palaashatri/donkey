// requested: 0x1300076f0
// resolved: FUN_1300076f0 @ 1300076f0


ulonglong FUN_1300076f0(longlong param_1,undefined8 param_2,longlong *param_3,undefined8 param_4)

{
  longlong *plVar1;
  undefined4 *puVar2;
  bool bVar3;
  undefined2 uVar4;
  int iVar5;
  undefined4 uVar6;
  longlong lVar7;
  undefined6 extraout_var_00;
  ulonglong uVar8;
  undefined7 extraout_var;
  undefined8 uVar9;
  
  switch(param_2) {
  case 0:
    netnode_check(param_1 + 0x78,"$ xtensa options",0,1);
    _guard_check_icall();
    FUN_130008760(param_1);
    return 1;
  case 2:
    setinf_flag(3,0x20,(int)*param_3 != 0);
    return 0;
  case 4:
    FUN_130007d20(param_1);
    return 0;
  case 5:
  case 0x56:
    iVar5 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,0x41);
    *(int *)(param_1 + 0x254) = iVar5;
    if (iVar5 == 0) {
      *(undefined4 *)(param_1 + 0x254) = 0x3f7fb7ff;
      *(undefined2 *)(param_1 + 0x259) = 0x101;
      *(undefined4 *)(param_1 + 0x250) = 0;
      FUN_130008760(param_1);
      return 0;
    }
    lVar7 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffe,0x41);
    *(bool *)(param_1 + 0x259) = lVar7 != 0;
    lVar7 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffd,0x41);
    *(bool *)(param_1 + 0x25a) = lVar7 != 0;
    uVar6 = netnode_altval(*(undefined8 *)(param_1 + 0x78),0xfffffffffffffffc,0x41);
    *(undefined4 *)(param_1 + 0x250) = uVar6;
    FUN_130008760(param_1);
    return 0;
  case 8:
    plVar1 = (longlong *)param_3[3];
    lVar7 = FUN_130008110(param_1,*param_3,(ulonglong)*(uint *)(param_3 + 1),param_3[2],
                          (char)param_3[4]);
    if (lVar7 == 0) {
      return 1;
    }
    if (plVar1 != (longlong *)0x0) {
      *plVar1 = lVar7;
    }
    return 0xffffffffffffffff;
  case 10:
    uVar4 = FUN_130002ca0(param_1,*param_3);
    return (longlong)(int)CONCAT62(extraout_var_00,uVar4);
  case 0xb:
    uVar9 = FUN_130005d30(param_1,*param_3,param_3,param_4);
    uVar8 = 0xffffffffffffffff;
    if ((int)uVar9 != 0) {
      uVar8 = 1;
    }
    return uVar8;
  case 0xc:
    FUN_1300072b0(param_1,(longlong *)*param_3);
    return 1;
  case 0xd:
    FUN_130007250(param_1,(longlong *)*param_3,param_3,param_4);
    return 1;
  case 0xe:
    FUN_130007350(param_1,(longlong *)*param_3,param_3[1],param_4);
    return 1;
  case 0xf:
    FUN_1300072d0(param_1,(longlong *)*param_3,param_3[1],param_4);
    return 1;
  case 0x11:
    FUN_130006cb0((longlong *)*param_3);
    return 1;
  case 0x13:
    uVar8 = FUN_130006dc0((longlong *)*param_3,(undefined1 *)param_3[1],param_3,param_4);
    return (uVar8 & 0xff) * 2 - 1;
  case 0x28:
    uVar8 = FUN_1300061a0(param_1,*param_3,param_3[1]);
    return uVar8 & 0xff;
  case 0x29:
    if ((*(uint *)param_3[3] & 0x4000) != 0) {
      uVar9 = FUN_130003840(param_1,(longlong *)*param_3,(longlong *)param_3[1],param_3[2],
                            (uint *)param_3[3]);
      return (longlong)(int)uVar9;
    }
    break;
  case 0x2a:
    if ((*(uint *)param_3[1] & 0x4000) != 0) {
      uVar9 = FUN_130003a90(param_1,*param_3,(uint *)param_3[1],param_4);
      return (longlong)(int)uVar9;
    }
    break;
  case 0x2b:
    iVar5 = FUN_1300043a0(param_1,*param_3);
    return (longlong)iVar5;
  case 0x2e:
    puVar2 = (undefined4 *)*param_3;
    bVar3 = FUN_130006120(param_1,param_3[1],param_3[2]);
    *puVar2 = (int)CONCAT71(extraout_var,bVar3);
    return 1;
  case 0x3b:
    if ((ulonglong *)*param_3 != (ulonglong *)0x0) {
      FUN_130005a20(param_1,(ulonglong *)*param_3);
    }
    return 1;
  case 0x3c:
    puVar2 = (undefined4 *)*param_3;
    uVar9 = FUN_130006110();
    *puVar2 = (int)uVar9;
    return 1;
  case 0x5e:
    FUN_1300088c0(*param_3);
    return 0;
  case 0x5f:
    netnode_check(param_1 + 0x78,"$ xtensa options",0,1);
    break;
  case 0x60:
    if (((*(longlong *)(param_1 + 0x78) == *param_3) && ((char)param_3[1] == 'A')) &&
       (0xfffffffb < (ulonglong)param_3[2])) {
      FUN_130007d20(param_1);
      return 1;
    }
  }
  return 0;
}

