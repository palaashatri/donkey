// requested: qmove
// resolved: qmove @ 1003bb1e0


uint qmove(undefined8 param_1,undefined8 param_2,uint param_3)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  undefined4 *puVar4;
  uint uVar5;
  int iVar6;
  longlong lStack_58;
  ulonglong uStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  ulonglong uStack_38;
  
                    /* 0x3bb1e0  1396  qmove */
  cVar1 = qfileexist(param_2);
  iVar6 = -1;
  if (cVar1 != '\0') {
    FUN_1003b6d70(&lStack_58,param_2);
    if (uStack_50 < 2) {
      puVar4 = (undefined4 *)_errno();
      *puVar4 = 0x2a;
      iVar2 = -1;
code_r0x0001003bb25d:
      func_0x0001003b4090(1);
    }
    else {
      iVar2 = _waccess(lStack_58,2);
      if (iVar2 != 0) goto code_r0x0001003bb25d;
    }
    if (lStack_58 != 0) {
      uStack_50 = 0;
      qfree();
    }
    uVar5 = 6;
    if (iVar2 == 0) {
      uVar5 = 2;
    }
    if ((uVar5 & param_3) != uVar5) {
      if (iVar2 == 0) {
        puVar4 = (undefined4 *)_errno();
        *puVar4 = 0x11;
      }
      func_0x0001003b4090(1);
      return uVar5;
    }
    if ((uVar5 & 4) != 0) {
      SetFileAttributesA(param_2,0x80);
    }
  }
  FUN_1003b6d70(&lStack_40,param_1);
  FUN_1003b6d70(&lStack_58,param_2);
  if ((uStack_38 < 2) || (uStack_50 < 2)) {
    puVar4 = (undefined4 *)_errno();
    *puVar4 = 0x2a;
  }
  else {
    iVar2 = MoveFileExW(lStack_40,lStack_58,1);
    if (iVar2 != 0) {
      iVar6 = 0;
      goto code_r0x0001003bb339;
    }
    uVar3 = GetLastError();
    puVar4 = (undefined4 *)_errno();
    *puVar4 = uVar3;
  }
  func_0x0001003b4090(1);
code_r0x0001003bb339:
  if (lStack_58 != 0) {
    uStack_50 = 0;
    qfree();
    lStack_58 = 0;
    uStack_48 = 0;
  }
  if (lStack_40 != 0) {
    uStack_38 = 0;
    qfree();
  }
  return -(uint)(iVar6 != 0);
}

