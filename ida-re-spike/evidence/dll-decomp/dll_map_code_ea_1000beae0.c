// requested: map_code_ea
// resolved: map_code_ea @ 1000beae0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void map_code_ea(longlong param_1,ulonglong param_2,undefined4 param_3)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  undefined8 uVar4;
  longlong *plVar5;
  longlong lVar6;
  longlong lVar7;
  undefined1 auStack_88 [32];
  longlong alStack_68 [4];
  ulonglong uStack_48;
  
                    /* 0xbeae0  1117  map_code_ea */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_88;
  uVar4 = FUN_10006d8f0(lVar1,*(undefined8 *)(param_1 + 0x10),0);
  cVar2 = is_off(uVar4,param_3);
  if (cVar2 == '\0') {
    plVar5 = (longlong *)FUN_10013ab00(lVar1 + 0x538,*(undefined8 *)(param_1 + 0x10));
    if (plVar5 != (longlong *)0x0) {
      lVar6 = get_segm_base(plVar5);
      if ((param_2 < (ulonglong)(*plVar5 - lVar6)) || ((ulonglong)(plVar5[1] - lVar6) <= param_2)) {
        alStack_68[0] = 0;
        alStack_68[1] = 0;
        alStack_68[2] = 0;
        lVar6 = FUN_10020d420(lVar1,alStack_68);
        if ((0 < lVar6) && (iVar3 = (int)alStack_68[1], 0 < iVar3)) {
          lVar6 = 0;
          do {
            plVar5 = (longlong *)
                     FUN_10013ab00(lVar1 + 0x538,*(undefined8 *)(alStack_68[0] + lVar6 * 8));
            if (plVar5 != (longlong *)0x0) {
              lVar7 = get_segm_base(plVar5);
              if ((((ulonglong)(*plVar5 - lVar7) <= param_2) &&
                  (param_2 < (ulonglong)(plVar5[1] - lVar7))) && (lVar7 != -1)) break;
            }
            lVar6 = lVar6 + 1;
          } while (lVar6 < iVar3);
        }
        if (alStack_68[0] != 0) {
          alStack_68[1] = 0;
          func_0x0001003afc60();
        }
      }
    }
  }
  else {
    get_refinfo(alStack_68,*(undefined8 *)(param_1 + 0x10),param_3);
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_88);
  return;
}

