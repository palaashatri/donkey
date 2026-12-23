// requested: 0x140001600
// resolved: FUN_140001600 @ 140001600


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001600(longlong param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  undefined *puVar2;
  undefined1 auStack_b8 [32];
  undefined4 auStack_98 [2];
  short asStack_90 [12];
  ushort uStack_78;
  short asStack_68 [27];
  char cStack_32;
  ulonglong uStack_28;
  
  uStack_28 = _DAT_14000a040 ^ (ulonglong)auStack_b8;
  lVar1 = func_0x000140005415(param_3,asStack_90,0x1c);
  if (lVar1 != 0x1c) goto code_r0x00014000174d;
  if (asStack_90[0] == 0x454e) {
    auStack_98[0] = 0;
  }
  else {
    if (((asStack_90[0] != 0x5a4d) && (asStack_90[0] != 0x4d5a)) || (uStack_78 < 0x40))
    goto code_r0x00014000174d;
    func_0x000140005421(param_3,0x3c,0);
    lVar1 = func_0x000140005415(param_3,auStack_98,4);
    if (lVar1 != 4) goto code_r0x00014000174d;
  }
  func_0x000140005421(param_3,auStack_98[0],0);
  lVar1 = func_0x000140005415(param_3,asStack_68,0x40);
  if ((lVar1 == 0x40) && (asStack_68[0] == 0x454e)) {
    puVar2 = &UNK_140008268;
    uRam000000014000a160 = (uint)(cStack_32 == '\x01');
    if (cStack_32 == '\x01') {
      puVar2 = &UNK_140008248;
    }
    lVar1 = func_0x000140006396(puVar2);
    if (lVar1 == 0) {
      *(undefined8 *)(param_1 + 8) = 0;
    }
    else {
      FUN_140003380(param_1,puVar2,lVar1);
    }
    FUN_140003380(param_2,&UNK_1400081b8,6);
  }
code_r0x00014000174d:
  FUN_140005510(uStack_28 ^ (ulonglong)auStack_b8);
  return;
}

