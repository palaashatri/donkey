// requested: tiplace_t__next
// resolved: tiplace_t__next @ 1001275b0


/* WARNING: Type propagation algorithm not settling */

bool tiplace_t__next(longlong param_1,longlong *param_2)

{
  uint uVar1;
  code *pcVar2;
  bool bVar3;
  char cVar4;
  undefined1 uVar5;
  uint uVar6;
  int iVar7;
  undefined8 uVar8;
  longlong lVar9;
  ulonglong uVar10;
  ulonglong uStackX_8;
  
                    /* 0x1275b0  1794  tiplace_t__next */
  uVar1 = *(uint *)(param_1 + 0x10);
  uVar10 = (ulonglong)uVar1;
  if (*(longlong *)(param_1 + 0x18) == -1) {
    if (param_2[2] == 0) {
      uVar6 = (**(code **)(*param_2 + 0x18))();
      if (uVar6 < uVar1) {
        return false;
      }
      lVar9 = uVar10 - 1;
    }
    else if (uVar10 < (ulonglong)param_2[5]) {
      lVar9 = (longlong)*(int *)(param_2[4] + uVar10 * 4);
    }
    else {
      lVar9 = -1;
    }
    if (lVar9 < 0) {
      return false;
    }
    uVar10 = lVar9 + 1;
    if (param_2[2] == 0) {
      iVar7 = (**(code **)(*param_2 + 0x18))(param_2);
      if (uVar10 < (ulonglong)(longlong)iVar7) {
        iVar7 = (int)lVar9 + 2;
        goto code_r0x000100127646;
      }
    }
    else if (uVar10 < (ulonglong)param_2[2]) {
      iVar7 = *(int *)(param_2[1] + uVar10 * 4);
      goto code_r0x000100127646;
    }
    iVar7 = 0;
code_r0x000100127646:
    if (iVar7 == 0) {
      return false;
    }
    *(int *)(param_1 + 0x10) = iVar7;
    *(undefined8 *)(param_1 + 0x18) = 0xfffffffffffffffe;
    *(undefined4 *)(param_1 + 8) = 0xffffffff;
    return iVar7 != 0;
  }
  uVar8 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658));
  lVar9 = FUN_1001232c0(uVar8,param_2,uVar10,1);
  if (lVar9 != 0) {
    uVar10 = *(ulonglong *)(param_1 + 0x18);
    if (uVar10 == 0xfffffffffffffffe) {
      if ((*(int *)(lVar9 + 0x60) == 0) && (*(char *)(lVar9 + 0x66) == '\0')) {
        cVar4 = *(char *)(lVar9 + 100);
        if (cVar4 == '\f') {
          lVar9 = FUN_100123ac0();
        }
        else if (cVar4 == '\r') {
          lVar9 = *(longlong *)(lVar9 + 0x28);
        }
        else {
          if (cVar4 == '\x1d') {
            lVar9 = FUN_100124140();
          }
          else {
            if (cVar4 != '-') {
              if (cVar4 != '=') {
                if (under_debugger == '\0') {
                  interr(0xc16);
                  pcVar2 = (code *)swi(3);
                  uVar5 = (*pcVar2)();
                  return (bool)uVar5;
                }
                pcVar2 = (code *)swi(3);
                uVar5 = (*pcVar2)();
                return (bool)uVar5;
              }
              goto code_r0x0001001276e2;
            }
            lVar9 = FUN_100123a80();
          }
          lVar9 = *(longlong *)(lVar9 + 8);
        }
        if (lVar9 == 0) goto code_r0x0001001276e2;
        bVar3 = true;
        uStackX_8 = 0;
      }
      else {
code_r0x0001001276e2:
        bVar3 = false;
      }
      if (bVar3) goto code_r0x0001001276ef;
    }
    else {
      cVar4 = FUN_100123cc0(lVar9,&uStackX_8);
      if ((cVar4 != '\0') && (uVar10 < uStackX_8)) {
        uStackX_8 = uVar10 + 1;
        goto code_r0x0001001276ef;
      }
    }
  }
  uStackX_8 = 0xffffffffffffffff;
code_r0x0001001276ef:
  *(ulonglong *)(param_1 + 0x18) = uStackX_8;
  return true;
}

