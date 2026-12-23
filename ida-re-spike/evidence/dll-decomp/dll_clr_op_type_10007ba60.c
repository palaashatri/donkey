// requested: clr_op_type
// resolved: clr_op_type @ 10007ba60


undefined8 clr_op_type(ulonglong param_1,uint param_2)

{
  longlong *plVar1;
  longlong lVar2;
  char cVar3;
  ulonglong uVar4;
  longlong *plVar5;
  undefined8 uVar6;
  uint uVar7;
  longlong *plVar8;
  uint uVar9;
  ulonglong uVar10;
  uint uVar11;
  
                    /* 0x7ba60  190  clr_op_type */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_10006d8f0(lVar2,param_1,0);
  if ((uVar4 >> 10 & 1) == 0) {
    return 0;
  }
  FUN_10006c370(0x10,param_1,param_2,0);
  if ((uVar4 & 0x60000) != 0) {
    plVar1 = *(longlong **)(lVar2 + 0x4e8);
    plVar5 = (longlong *)plVar1[1];
    cVar3 = *(char *)((longlong)plVar5 + 0x19);
    plVar8 = plVar1;
    while (cVar3 == '\0') {
      if ((ulonglong)plVar5[4] < param_1) {
        plVar5 = plVar5 + 2;
      }
      else {
        plVar8 = plVar5;
      }
      plVar5 = (longlong *)*plVar5;
      cVar3 = *(char *)((longlong)plVar5 + 0x19);
    }
    if (((*(char *)((longlong)plVar8 + 0x19) == '\0') && ((ulonglong)plVar8[4] <= param_1)) &&
       (plVar8 != plVar1)) {
      uVar9 = *(uint *)(plVar8 + 5);
    }
    else {
      uVar9 = 0;
    }
    uVar7 = param_2 & 0xf;
    if (uVar7 == 0) {
      uVar11 = uVar9 & 0xffeffeff;
    }
    else {
      uVar11 = uVar9;
      if ((uVar7 != 1) && (uVar7 == 0xf)) {
        uVar11 = uVar9 & 0xffeffeff;
      }
      uVar11 = uVar11 & 0xffdffdff;
    }
    if (uVar9 != uVar11) {
      uVar10 = uVar4 & 0xfffffffffffbffff;
      if ((uVar11 & 0x300) != 0) {
        uVar10 = uVar4;
      }
      set_aflags(param_1,uVar11);
      uVar4 = uVar10 & 0xfffffffffffdffff;
      if ((uVar11 & 0x300000) != 0) {
        uVar4 = uVar10;
      }
    }
  }
  uVar6 = FUN_100074200(lVar2,param_1,uVar4,param_2);
  cVar3 = FUN_100077270(lVar2,param_1,uVar6);
  if ((cVar3 != '\0') && (pcRam0000000101fddab8 != (code *)0x0)) {
    (*pcRam0000000101fddab8)(param_1,1);
  }
  FUN_10006c370(0x11,param_1,param_2);
  return 1;
}

