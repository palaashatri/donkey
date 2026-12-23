// requested: 0x140001000
// resolved: FUN_140001000 @ 140001000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001000(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  undefined4 uVar2;
  undefined8 uVar3;
  undefined *puVar4;
  undefined1 auStack_1b8 [32];
  undefined1 auStack_198 [28];
  short sStack_17c;
  int iStack_138;
  short sStack_134;
  short sStack_110;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140008040 ^ (ulonglong)auStack_1b8;
  func_0x000140003e4a(param_3,0,0);
  uVar3 = 0x100;
  lVar1 = func_0x000140003e3e(param_3,&iStack_138,0x100);
  if (lVar1 == 0x100) {
    if (iStack_138 == 0x53cf45c7) {
      if (sStack_134 != 0) goto code_r0x00014000112c;
      uVar3 = 200;
      uVar2 = 1;
    }
    else {
      if ((iStack_138 != 0x53c145c7) || (sStack_110 != 1)) goto code_r0x00014000112c;
      uVar2 = 2;
    }
    func_0x000140003e4a(param_3,uVar3,0);
    lVar1 = func_0x000140003e3e(param_3,auStack_198,0x58);
    if (lVar1 == 0x58) {
      if (sStack_17c == 1) {
        puVar4 = &UNK_140005438;
      }
      else if (sStack_17c == 2) {
        puVar4 = &UNK_140005448;
      }
      else if (sStack_17c == 3) {
        puVar4 = &UNK_140005450;
      }
      else {
        puVar4 = &UNK_140005458;
      }
      FUN_140003c50(param_1,&UNK_140005468,uVar2,puVar4);
      FUN_140001880(param_2,&UNK_140005474,6);
    }
  }
code_r0x00014000112c:
  FUN_140003f90(uStack_38 ^ (ulonglong)auStack_1b8);
  return;
}

