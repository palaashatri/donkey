// requested: 0x1400224f0
// resolved: FUN_1400224f0 @ 1400224f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1400224f0(undefined8 param_1,longlong param_2,undefined8 param_3)

{
  ulonglong uVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined *puVar6;
  short sVar7;
  undefined *puVar8;
  undefined1 auStack_548 [32];
  undefined *puStack_528;
  undefined4 uStack_518;
  undefined *puStack_510;
  ulonglong uStack_508;
  undefined8 uStack_500;
  undefined1 auStack_4f8 [496];
  undefined *puStack_308;
  undefined1 auStack_300 [16];
  ushort uStack_2f0;
  short sStack_2ee;
  undefined1 uStack_290;
  char cStack_28f;
  undefined1 auStack_288 [576];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_14006e100 ^ (ulonglong)auStack_548;
  uStack_518 = 0;
  FUN_140023ea0(auStack_4f8,param_3,0);
  FUN_140023bc0(auStack_288,param_3,0);
  puStack_308 = &UNK_140025510;
  cVar2 = FUN_140041eb0(auStack_4f8);
  if (cVar2 == '\0') goto code_r0x000140022785;
  cVar2 = FUN_140041680(auStack_4f8);
  sVar7 = sStack_2ee;
  if (cVar2 == '\0') goto code_r0x000140022785;
  puVar6 = &UNK_14004fc38;
  if (uStack_2f0 < 0xff01) {
    if (uStack_2f0 == 0xff00) {
code_r0x000140022604:
      puVar6 = &UNK_140062820;
    }
    else if (uStack_2f0 == 0) {
      puVar6 = &UNK_1400627d8;
    }
    else if (uStack_2f0 == 1) {
      puVar6 = &UNK_1400627e0;
    }
    else if (uStack_2f0 == 2) {
      puVar6 = &UNK_1400627f0;
    }
    else if (uStack_2f0 == 3) {
      puVar6 = &UNK_140062800;
    }
    else if (uStack_2f0 == 4) {
      puVar6 = &UNK_140062810;
    }
  }
  else if (uStack_2f0 == 0xff80) {
    puVar6 = &UNK_140062838;
    if (sStack_2ee != 8) {
      puVar6 = &UNK_14004fc38;
    }
  }
  else if (uStack_2f0 == 0xffa0) {
    puVar6 = &UNK_140062840;
    if (sStack_2ee != 8) {
      puVar6 = &UNK_14004fc38;
    }
  }
  else if (uStack_2f0 == 0xffa4) {
    if (sStack_2ee == 0x15) {
      puVar6 = &UNK_140062850;
    }
  }
  else if (uStack_2f0 == 0xffff) goto code_r0x000140022604;
  lVar3 = func_0x00014003ab70(auStack_4f8);
  puStack_510 = (undefined *)0x0;
  uStack_508 = 0;
  uStack_500 = 0;
  if (lVar3 != 0) {
    lVar4 = func_0x00014004945a(lVar3);
    uVar1 = lVar4 + 1;
    puVar5 = (undefined *)0x0;
    if (uVar1 != 0) {
      puVar5 = (undefined *)func_0x000140047f00(&puStack_510,0,uVar1,1);
      puStack_510 = puVar5;
    }
    uStack_508 = uVar1;
    func_0x000140049412(puVar5,lVar3,lVar4);
    puStack_510[lVar4] = 0;
    sVar7 = sStack_2ee;
  }
  uStack_518 = 1;
  if (uStack_508 < 2) {
    FUN_14001f270(&puStack_510,&UNK_140063298,sVar7);
  }
  puVar5 = &UNK_14004b800;
  if (uStack_508 != 0) {
    puVar5 = puStack_510;
  }
  puVar8 = &UNK_14004b80a;
  if (cStack_28f != '\0') {
    puVar8 = &UNK_140064b88;
  }
  puStack_528 = puVar6;
  FUN_14001f270(param_1,&UNK_140064b90,puVar8,puVar5);
  if (puStack_510 != (undefined *)0x0) {
    uStack_508 = 0;
    func_0x000140047ef4();
  }
  lVar3 = FUN_1400301f0(auStack_288,auStack_4f8,auStack_300,uStack_290);
  if ((lVar3 == 0) || (lVar4 = func_0x00014004945a(lVar3), lVar4 == 0)) {
    *(undefined8 *)(param_2 + 8) = 0;
  }
  else {
    FUN_1400010c0(param_2,lVar3,lVar4);
  }
code_r0x000140022785:
  FUN_1400247a0(auStack_288);
  FUN_140024a40(auStack_4f8);
  FUN_140048360(uStack_48 ^ (ulonglong)auStack_548);
  return;
}

