// requested: print_decls
// resolved: print_decls @ 100285a60


int print_decls(undefined8 param_1,longlong param_2,longlong *param_3,undefined4 param_4)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  ulonglong uVar4;
  uint uVar5;
  ulonglong uVar6;
  undefined1 auStack_48 [8];
  longlong lStack_40;
  undefined8 uStack_38;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  char cStack_10;
  
                    /* 0x285a60  1311  print_decls */
  if (param_2 == 0) {
    param_2 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  if ((*(byte *)(param_2 + 0x20) & 0x10) != 0) {
    if (param_3 == (longlong *)0x0) {
      lVar1 = *(longlong *)(param_2 + 0x40);
      if ((((lVar1 == 0) || ((*(byte *)(lVar1 + 8) & 2) == 0)) ||
          (iVar2 = *(int *)(lVar1 + 0x30), iVar2 == 1)) || (0xfffffffd < iVar2 - 1U)) {
        uVar4 = 0;
      }
      else {
        uVar4 = (ulonglong)(iVar2 - 1);
      }
    }
    else {
      uVar4 = (ulonglong)*(uint *)(param_3 + 1);
    }
    uVar3 = (uint)uVar4;
    if (uVar3 != 0) {
      FUN_100273d70(auStack_48);
      uVar6 = 0;
      if (uVar3 != 0) {
        if (param_3 == (longlong *)0x0) {
          do {
            uVar5 = (int)uVar6 + 1;
            uVar6 = (ulonglong)uVar5;
            FUN_10027b100(auStack_48,uVar6,param_4);
          } while (uVar5 < uVar3);
        }
        else {
          do {
            FUN_10027b100(auStack_48,*(undefined4 *)(uVar6 + *param_3),param_4);
            uVar6 = uVar6 + 4;
            uVar4 = uVar4 - 1;
          } while (uVar4 != 0);
        }
      }
      iVar2 = FUN_100280100(auStack_48,param_1,param_4);
      if (cStack_10 != '\0') {
        iVar2 = -iVar2;
      }
      if (lStack_28 != 0) {
        uStack_20 = 0;
        func_0x0001003afc60();
        lStack_28 = 0;
        uStack_18 = 0;
      }
      if (lStack_40 == 0) {
        return iVar2;
      }
      uStack_38 = 0;
      func_0x0001003afc60();
      return iVar2;
    }
  }
  return 0;
}

