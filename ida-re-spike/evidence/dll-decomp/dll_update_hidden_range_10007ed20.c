// requested: update_hidden_range
// resolved: update_hidden_range @ 10007ed20


undefined8 update_hidden_range(longlong *param_1)

{
  longlong *plVar1;
  ulonglong uVar2;
  longlong lVar3;
  longlong *plVar4;
  undefined8 uVar5;
  code *pcVar6;
  char cVar7;
  longlong *plVar8;
  longlong lVar9;
  undefined8 uVar10;
  longlong lStackX_10;
  longlong lStack_48;
  ulonglong uStack_40;
  undefined8 uStack_38;
  
                    /* 0x7ed20  1839  update_hidden_range */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  *(undefined8 *)(lVar3 + 0x510) = 0;
  *(undefined8 *)(lVar3 + 0x518) = 0xffffffffffffffff;
  *(undefined8 *)(lVar3 + 0x528) = 0xffffffffffffffff;
  *(undefined8 *)(lVar3 + 0x520) = 0xffffffffffffffff;
  if ((param_1 != (longlong *)0x0) && (*(longlong *)(lVar3 + 0x4b8) != 0)) {
    plVar8 = (longlong *)FUN_1001ca2c0(*(longlong *)(lVar3 + 0x4b8),*param_1);
    plVar4 = *(longlong **)(lVar3 + 0x4b8);
    if (plVar8 != (longlong *)(plVar4[1] * 0x10 + *plVar4)) {
      if ((*(longlong *)*plVar8 == *param_1) && (((longlong *)*plVar8)[1] == param_1[1])) {
        plVar1 = plVar4 + 8;
        if ((*(int *)((longlong)plVar4 + 0xbc) != 0) || (cVar7 = must_journal(), cVar7 != '\0')) {
          plVar4[0x13] = plVar4[9];
          uVar2 = plVar4[9] + 1;
          if ((ulonglong)plVar4[10] < uVar2) {
            lVar9 = qvector_reserve(plVar1,*plVar1,uVar2,1);
            *plVar1 = lVar9;
          }
          *(undefined1 *)(*plVar1 + plVar4[9]) = 2;
          plVar4[9] = plVar4[9] + 1;
          func_0x000100139e50(plVar4 + 0xb,&lStackX_10,param_1);
          if (lStackX_10 == plVar4[0xc]) {
            FUN_10004c210(&UNK_10199c9e0);
            reset_undo();
          }
          else {
            plVar4 = (longlong *)(lStackX_10 + 0x18);
            FUN_10013a520(plVar1,plVar4);
            lStack_48 = 0;
            uStack_40 = 0;
            uStack_38 = 0;
            FUN_10013a580(lVar3 + 0x498,&lStack_48,param_1);
            uVar2 = uStack_40;
            lVar9 = lStack_48;
            if (0xffffffff < uStack_40) {
              if (under_debugger == '\0') {
                interr(5);
                pcVar6 = (code *)swi(3);
                uVar10 = (*pcVar6)();
                return uVar10;
              }
              pcVar6 = (code *)swi(3);
              uVar10 = (*pcVar6)();
              return uVar10;
            }
            FUN_10004bdc0(plVar1,uStack_40 & 0xffffffff);
            FUN_1000497a0(plVar1,lVar9,uVar2);
            FUN_100139f20(plVar1);
            lVar9 = *plVar4;
            uVar10 = *(undefined8 *)(lStackX_10 + 0x20);
            uVar5 = *(undefined8 *)(lStackX_10 + 0x28);
            *plVar4 = lStack_48;
            *(ulonglong *)(lStackX_10 + 0x20) = uStack_40;
            *(undefined8 *)(lStackX_10 + 0x28) = uStack_38;
            lStack_48 = lVar9;
            uStack_40 = uVar10;
            uStack_38 = uVar5;
            if (lVar9 != 0) {
              uStack_40 = 0;
              qfree();
            }
          }
        }
        lVar3 = *(longlong *)(lVar3 + 0x4b8);
        if ((longlong *)*plVar8 != param_1) {
          func_0x0001015f0de4((longlong *)*plVar8,param_1,*(undefined4 *)(lVar3 + 0x20));
        }
        *(undefined1 *)((longlong)plVar8 + 0xc) = 1;
        *(longlong **)(lVar3 + 0x18) = plVar8;
        return 1;
      }
    }
  }
  return 0;
}

