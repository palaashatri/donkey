// requested: set_visible_func
// resolved: set_visible_func @ 100224560


void set_visible_func(longlong param_1,byte param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  int iVar3;
  char cVar4;
  char cVar5;
  longlong lVar6;
  undefined8 *puVar7;
  ulonglong uVar8;
  char cVar9;
  undefined8 *puStack_48;
  int iStack_40;
  
                    /* 0x224560  1702  set_visible_func */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 != 0) {
    cVar9 = '\0';
    cVar5 = '\0';
    uVar1 = *(ulonglong *)(param_1 + 0x10);
    if ((uVar1 >> 0xf & 1) == 0) {
      FUN_100048a40(&puStack_48,param_1,0xffffffffffffffff);
      iStack_40 = -1;
      if (puStack_48 != (undefined8 *)0x0) {
        while( true ) {
          iVar3 = iStack_40;
          if ((iStack_40 < 0) || (*(int *)(puStack_48 + 0x10) <= iStack_40)) {
            puVar7 = puStack_48;
          }
          else {
            puVar7 = (undefined8 *)((longlong)iStack_40 * 0x10 + puStack_48[0x11]);
          }
          lVar6 = FUN_10013ab00(lVar2 + 0x588,*puVar7);
          if (lVar6 != 0) {
            uVar1 = *(ulonglong *)(lVar6 + 0x10);
            if ((~((byte)uVar1 >> 6) & 1) != param_2) {
              uVar8 = uVar1 | 0x40;
              if (param_2 != 0) {
                uVar8 = uVar1 & 0xffffffffffffffbf;
              }
              *(ulonglong *)(lVar6 + 0x10) = uVar8;
              cVar4 = update_func(lVar6);
              cVar5 = cVar9;
              if (cVar4 != '\0') {
                cVar5 = '\x01';
                cVar9 = '\x01';
              }
            }
          }
          if (*(int *)(puStack_48 + 0x10) <= iVar3 + 1) break;
          iStack_40 = iVar3 + 1;
        }
      }
      if (puStack_48 != (undefined8 *)0x0) {
        FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puStack_48);
      }
    }
    else if ((~((byte)uVar1 >> 6) & 1) == param_2) {
      cVar5 = '\0';
    }
    else {
      uVar8 = uVar1 | 0x40;
      if (param_2 != 0) {
        uVar8 = uVar1 & 0xffffffffffffffbf;
      }
      *(ulonglong *)(param_1 + 0x10) = uVar8;
      cVar5 = update_func(param_1);
    }
    if (cVar5 != '\0') {
      func_0x0001000704a0(lVar2);
    }
  }
  return;
}

