// requested: auto_apply_type
// resolved: auto_apply_type @ 1000f16f0


/* WARNING: Removing unreachable block (ram,0x0001000ed4eb) */

void auto_apply_type(ulonglong param_1,longlong param_2)

{
  longlong *plVar1;
  undefined8 *puVar2;
  int iVar3;
  uint uVar4;
  ulonglong uVar5;
  undefined8 uVar6;
  longlong lVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  undefined8 uStackX_8;
  
                    /* 0xf16f0  70  auto_apply_type */
  puVar2 = *(undefined8 **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar5 = func_0x000100131b40();
  if ((((uVar5 & 2) == 0) && (param_1 != 0xffffffffffffffff)) &&
     (lVar7 = plVar1[3], param_1 <= *(ulonglong *)(lVar7 + 0x10))) {
    uVar5 = 0x100000000;
    if (*(int *)(lVar7 + 0x18) == 8) {
      uVar5 = 0xffffffffffffffff;
    }
    uVar8 = param_1 + 1;
    if (uVar5 < param_1 + 1) {
      uVar8 = uVar5;
    }
    uVar6 = *(undefined8 *)(*plVar1 + 0x5e0);
    iVar3 = FUN_1000eebf0(0x32);
    uVar4 = getinf(10);
    if ((*(uint *)(&UNK_101997370 + (longlong)iVar3 * 4) & uVar4) != 0) {
      uVar5 = param_1;
      if (uVar8 < param_1) {
        uVar5 = uVar8;
        uVar8 = param_1;
      }
      uVar9 = 0xfffffffffffffffe;
      if (uVar8 != 0xffffffffffffffff) {
        uVar9 = uVar8;
      }
      if (uVar5 != uVar9) {
        FUN_1000ef140(uVar6,iVar3,uVar5);
      }
    }
  }
  uVar6 = ea2node(param_1);
  lVar7 = func_0x000100363820(puVar2 + 7,*puVar2,uVar6,0x41);
  if ((lVar7 == 0) || ((lVar7 == -1 && (param_2 != -1)))) {
    uStackX_8 = ea2node(param_2);
    func_0x0001003639d0(puVar2 + 7,*puVar2,uVar6,&uStackX_8,8,0x41);
  }
  return;
}

