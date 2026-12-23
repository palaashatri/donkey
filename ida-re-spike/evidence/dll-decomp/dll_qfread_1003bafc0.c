// requested: qfread
// resolved: qfread @ 1003bafc0


longlong qfread(longlong param_1,undefined8 param_2,longlong param_3)

{
  code *pcVar1;
  int iVar2;
  undefined4 *puVar3;
  longlong lVar4;
  undefined4 uVar5;
  
                    /* 0x3bafc0  1367  qfread */
  if (param_3 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      lVar4 = (*pcVar1)();
      return lVar4;
    }
    pcVar1 = (code *)swi(3);
    lVar4 = (*pcVar1)();
    return lVar4;
  }
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar3 = (undefined4 *)_errno();
    *puVar3 = 9;
    func_0x0001003b4090(1);
    return -1;
  }
  lVar4 = 0;
  if (param_3 != 0) {
    lVar4 = fread(param_2,1,param_3,param_1);
    if (lVar4 != param_3) {
      iVar2 = feof(param_1);
      uVar5 = 1;
      if (iVar2 != 0) {
        uVar5 = 3;
      }
      func_0x0001003b4090(uVar5);
    }
  }
  return lVar4;
}

