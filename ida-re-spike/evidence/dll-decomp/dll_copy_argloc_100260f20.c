// requested: copy_argloc
// resolved: copy_argloc @ 100260f20


void copy_argloc(int *param_1,int *param_2)

{
  int iVar1;
  longlong *plVar2;
  ulonglong uVar3;
  code *pcVar4;
  undefined8 uVar5;
  longlong *plVar6;
  longlong lVar7;
  undefined8 *puVar8;
  ulonglong uVar9;
  
                    /* 0x260f20  203  copy_argloc */
  lVar7 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_2 != param_1) {
    FUN_10025f3e0();
    iVar1 = *param_2;
    switch(iVar1) {
    case 0:
      break;
    case 1:
    case 3:
    case 4:
    case 6:
      *(undefined8 *)(param_1 + 2) = *(undefined8 *)(param_2 + 2);
      break;
    case 2:
      plVar6 = (longlong *)qalloc_or_throw(0x18);
      uVar9 = 0;
      if (plVar6 == (longlong *)0x0) {
        plVar6 = (longlong *)0x0;
      }
      else {
        plVar2 = *(longlong **)(param_2 + 2);
        *plVar6 = 0;
        plVar6[1] = 0;
        plVar6[2] = 0;
        uVar3 = plVar2[1];
        if (uVar3 != 0) {
          lVar7 = qalloc_or_throw(uVar3 * 0x18);
          *plVar6 = lVar7;
          plVar6[2] = uVar3;
          do {
            lVar7 = *plVar6 + uVar9 * 0x18;
            if (lVar7 != 0) {
              FUN_10025f2e0(lVar7,uVar9 * 0x18 + *plVar2);
            }
            uVar9 = uVar9 + 1;
          } while (uVar9 < uVar3);
          plVar6[1] = uVar3;
        }
      }
      *(longlong **)(param_1 + 2) = plVar6;
      break;
    case 5:
      puVar8 = (undefined8 *)FUN_1015ef998(0x10);
      if (puVar8 == (undefined8 *)0x0) {
        param_1[2] = 0;
        param_1[3] = 0;
      }
      else {
        uVar5 = (*(undefined8 **)(param_2 + 2))[1];
        *puVar8 = **(undefined8 **)(param_2 + 2);
        puVar8[1] = uVar5;
        *(undefined8 **)(param_1 + 2) = puVar8;
      }
      break;
    default:
      if (((iVar1 < 7) || (*(ulonglong *)(lVar7 + 0x8e0) <= (ulonglong)(iVar1 - 7))) ||
         (lVar7 = *(longlong *)(*(longlong *)(lVar7 + 0x8d8) + -0x38 + (longlong)iVar1 * 8),
         lVar7 == 0)) {
        if (under_debugger == '\0') {
          interr(0x44a);
          pcVar4 = (code *)swi(3);
          (*pcVar4)();
          return;
        }
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      (**(code **)(lVar7 + 0x10))(param_1,param_2);
    }
    *param_1 = *param_2;
  }
  return;
}

