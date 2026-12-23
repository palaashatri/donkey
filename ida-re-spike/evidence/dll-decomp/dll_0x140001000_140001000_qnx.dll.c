// requested: 0x140001000
// resolved: FUN_140001000 @ 140001000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001000(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  ulonglong uVar2;
  int iVar3;
  undefined8 uVar4;
  undefined1 auStack_b8 [32];
  ushort uStack_98;
  uint uStack_96;
  char cStack_88;
  char cStack_87;
  ushort uStack_86;
  short sStack_84;
  byte bStack_80;
  short sStack_7e;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140005040 ^ (ulonglong)auStack_b8;
  lVar1 = func_0x000140001c1f(param_3,&cStack_88,0x46);
  if (((((lVar1 == 0x46) && (cStack_88 == '\0')) && (cStack_87 == '\0')) && (sStack_84 == 0)) &&
     (((sStack_7e == 0x182 || (sStack_7e == 0x11e)) &&
      ((int)((ulonglong)uStack_86 - 0x30 >> 2) - 1U < 4)))) {
    uStack_98 = 0xffff;
    uVar2 = func_0x000140001c25(param_3);
    iVar3 = uStack_86 + 6;
    while (uStack_98 != 5) {
      func_0x000140001c2b(param_3,iVar3,0);
      lVar1 = func_0x000140001c1f(param_3,&uStack_98,6);
      if ((lVar1 != 6) || (9 < uStack_98)) goto code_r0x00014000116c;
      switch(uStack_98) {
      case 0:
      case 9:
        goto code_r0x00014000116c;
      case 5:
      case 7:
        if (uStack_96 != 6) goto code_r0x00014000116c;
      }
      if (uVar2 < (ulonglong)uStack_96 + 6) goto code_r0x00014000116c;
      iVar3 = iVar3 + 6 + uStack_96;
    }
    uVar4 = 0x10;
    if ((bStack_80 & 2) != 0) {
      uVar4 = 0x20;
    }
    FUN_140001b00(param_1,&UNK_140003250,uVar4);
    FUN_140001a20(param_2,&UNK_140003264,6);
  }
  else {
code_r0x00014000116c:
  }
  FUN_140001cd0(uStack_38 ^ (ulonglong)auStack_b8);
  return;
}

