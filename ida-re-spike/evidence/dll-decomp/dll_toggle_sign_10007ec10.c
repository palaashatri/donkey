// requested: toggle_sign
// resolved: toggle_sign @ 10007ec10


undefined8 toggle_sign(ulonglong param_1,uint param_2)

{
  longlong *plVar1;
  undefined8 uVar2;
  char cVar3;
  uint uVar4;
  ulonglong uVar5;
  longlong *plVar6;
  longlong *plVar7;
  
                    /* 0x7ec10  1802  toggle_sign */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  FUN_10006c370(0x10,param_1,param_2,0);
  uVar5 = FUN_10006d8f0(uVar2,param_1,0);
  uVar4 = (uint)uVar5 & 0x600;
  if ((uVar5 & 0x20000) == 0) {
    if (uVar4 == 0x600) {
code_r0x000100078a25:
      uVar4 = param_2 & 0xf;
      if (uVar4 == 0) {
        func_0x000100076c20(param_1);
      }
      else {
        if ((uVar4 != 1) && (uVar4 == 0xf)) {
          func_0x000100076c20(param_1);
        }
        plVar1 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
        plVar6 = (longlong *)plVar1[1];
        cVar3 = *(char *)((longlong)plVar6 + 0x19);
        plVar7 = plVar1;
        while (cVar3 == '\0') {
          if ((ulonglong)plVar6[4] < param_1) {
            plVar6 = plVar6 + 2;
          }
          else {
            plVar7 = plVar6;
          }
          plVar6 = (longlong *)*plVar6;
          cVar3 = *(char *)((longlong)plVar6 + 0x19);
        }
        if (((*(char *)((longlong)plVar7 + 0x19) == '\0') && ((ulonglong)plVar7[4] <= param_1)) &&
           (plVar7 != plVar1)) {
          if ((*(uint *)(plVar7 + 5) | 0x200000) != *(uint *)(plVar7 + 5)) {
            set_aflags(param_1);
          }
        }
        else {
          set_aflags(param_1,0x200000);
        }
      }
      if ((uVar5 & 0x20000) != 0) goto code_r0x000100078aea;
    }
    cVar3 = FUN_100077350(uVar2,param_1,0x20000);
  }
  else {
    if (uVar4 == 0x600) {
      cVar3 = func_0x000100070630(param_1,param_2);
      if (cVar3 == '\0') goto code_r0x000100078a25;
      uVar4 = param_2 & 0xf;
      if (uVar4 == 0) {
        func_0x000100067140(param_1);
      }
      else {
        if ((uVar4 != 1) && (uVar4 == 0xf)) {
          func_0x000100067140(param_1);
        }
        plVar1 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
        plVar6 = (longlong *)plVar1[1];
        cVar3 = *(char *)((longlong)plVar6 + 0x19);
        plVar7 = plVar1;
        while (cVar3 == '\0') {
          if ((ulonglong)plVar6[4] < param_1) {
            plVar6 = plVar6 + 2;
          }
          else {
            plVar7 = plVar6;
          }
          plVar6 = (longlong *)*plVar6;
          cVar3 = *(char *)((longlong)plVar6 + 0x19);
        }
        if (((*(char *)((longlong)plVar7 + 0x19) == '\0') && ((ulonglong)plVar7[4] <= param_1)) &&
           ((plVar7 != plVar1 && ((*(uint *)(plVar7 + 5) & 0xffdfffff) != *(uint *)(plVar7 + 5)))))
        {
          set_aflags(param_1);
        }
      }
      cVar3 = func_0x000100070630(param_1,param_2 - 1);
      if (cVar3 == '\0') goto code_r0x000100078aea;
    }
    cVar3 = FUN_1000672b0(uVar2,param_1,0x20000);
  }
  if ((cVar3 != '\0') && (pcRam0000000101fddab8 != (code *)0x0)) {
    (*pcRam0000000101fddab8)(param_1,1);
  }
code_r0x000100078aea:
  cVar3 = is_enum(uVar5,param_2);
  if ((cVar3 != '\0') || (cVar3 = is_stroff(uVar5,param_2), cVar3 != '\0')) {
    FUN_1000edaf0(uVar2,param_1,param_1 + 1,0x28);
  }
  FUN_10006c370(0x11,param_1,param_2);
  return 1;
}

