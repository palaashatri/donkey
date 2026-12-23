// requested: 0x130012250
// resolved: FUN_130012250 @ 130012250


bool FUN_130012250(longlong param_1,undefined4 *param_2,undefined8 *param_3,undefined4 param_4)

{
  byte bVar1;
  char cVar2;
  int iVar3;
  ulonglong uVar4;
  undefined2 in_stack_ffffffffffffff78;
  byte bVar5;
  undefined4 auStack_78 [2];
  undefined8 uStack_70;
  undefined1 auStack_68 [8];
  longlong lStack_60;
  undefined8 uStack_58;
  longlong lStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  char cStack_c;
  
  bVar5 = (byte)((ushort)in_stack_ffffffffffffff78 >> 8);
  bVar1 = func_0x0001300317bb(*param_3,2);
  if ((bVar1 & 0x3f) == 1) {
    return true;
  }
  cVar2 = FUN_130016b50(param_4);
  if (cVar2 != '\0') {
    iVar3 = func_0x0001300317af(0,*param_3,0);
    if ((iVar3 != 0) && (iVar3 != -1)) {
      FUN_13000dec0(auStack_68,0,0);
      if (cStack_c != '\0') {
        iVar3 = FUN_130010290(auStack_68,param_3,param_2,0,0);
        if (lStack_48 != 0) {
          uStack_40 = 0;
          func_0x000130031551();
          lStack_48 = 0;
          uStack_38 = 0;
        }
        if (lStack_60 != 0) {
          uStack_58 = 0;
          func_0x000130031551();
        }
        return iVar3 == 1;
      }
      if (lStack_48 != 0) {
        uStack_40 = 0;
        func_0x000130031551();
        lStack_48 = 0;
        uStack_38 = 0;
      }
      if (lStack_60 != 0) {
        uStack_58 = 0;
        func_0x000130031551();
      }
    }
    return false;
  }
  cVar2 = FUN_13001b4d0(param_1,param_3);
  if (cVar2 != '\0') {
    return false;
  }
  iVar3 = FUN_130023620(param_1);
  if (iVar3 == 9) {
    auStack_78[0] = 0;
    uStack_70 = 0;
    iVar3 = FUN_1300130d0(param_1,param_3,auStack_78);
    if (-1 < iVar3) {
      if (iVar3 == 0) {
        func_0x000130031785(param_2,auStack_78);
      }
      else {
        func_0x00013003178b(param_2);
        *param_2 = 3;
        param_2[2] = 3;
      }
      func_0x00013003178b(auStack_78);
      return true;
    }
    func_0x00013003178b(auStack_78);
  }
  uVar4 = func_0x0001300317af(0,*param_3,0);
  cVar2 = func_0x000130031509(0x43,0x20);
  if (cVar2 != '\0') {
    cVar2 = FUN_1300165d0(param_3);
    if (cVar2 != '\0') {
      FUN_130010770(param_2,0x24,
                    (uint)(*(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) >> 3) &
                    (uint)(uVar4 + 7 >> 3),uVar4 & 0xffffffff,(ushort)bVar5 << 8);
      return true;
    }
    bVar1 = func_0x0001300317bb(*param_3,2);
    if ((bVar1 & 0xf) == 9) {
      if (8 < uVar4) {
        FUN_13001f1c0(param_2,0x25,0x24);
        return true;
      }
      func_0x00013003178b();
      param_2[2] = 0x24;
      goto code_r0x0001300124c0;
    }
  }
  bVar1 = func_0x000130031509(3,4);
  if (uVar4 == (ulonglong)bVar1 * 8 + 8) {
    FUN_13001f1c0(param_2,4,3);
    return true;
  }
  func_0x00013003178b(param_2);
  param_2[2] = 3;
code_r0x0001300124c0:
  *param_2 = 3;
  return true;
}

