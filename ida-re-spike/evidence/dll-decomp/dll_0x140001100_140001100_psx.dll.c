// requested: 0x140001100
// resolved: FUN_140001100 @ 140001100


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001100(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  int iVar1;
  uint uVar2;
  longlong lVar3;
  longlong lVar4;
  undefined *puVar5;
  uint uVar6;
  undefined8 uVar7;
  bool bVar8;
  undefined1 auStack_c8 [32];
  byte bStack_a8;
  byte bStack_a7;
  byte bStack_a6;
  char cStack_a5;
  byte abStack_a4 [12];
  undefined1 auStack_98 [80];
  undefined1 auStack_48 [16];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_140008080 ^ (ulonglong)auStack_c8;
  func_0x000140004916(param_3,0,0);
  lVar3 = func_0x00014000490a(param_3,auStack_98,0x4c);
  if ((lVar3 == 0x4c) &&
     ((iVar1 = strncmp(auStack_98,&UNK_140006518,8), iVar1 == 0 ||
      (iVar1 = strncmp(auStack_98,&UNK_140006528,8), iVar1 == 0)))) {
    puVar5 = &UNK_140006390;
    uVar7 = 0x1a;
  }
  else {
    func_0x000140004916(param_3,0,0);
    lVar3 = func_0x00014000490a(param_3,auStack_48,0x10);
    if ((lVar3 == 0x10) && (iVar1 = func_0x0001400059a8(auStack_48,&UNK_140006540,0x10), iVar1 == 0)
       ) {
      puVar5 = &UNK_1400063b0;
      uVar7 = 0x19;
    }
    else {
      func_0x000140004916(param_3,0,0);
      lVar3 = func_0x00014000490a(param_3,abStack_a4,4);
      uVar6 = 0;
      if (lVar3 == 4) {
        lVar3 = 0;
        do {
          lVar4 = lVar3 + 1;
          if (abStack_a4[lVar3] != (&UNK_140006538)[lVar3]) {
            uVar2 = -(uint)(abStack_a4[lVar3] < (byte)(&UNK_140006538)[lVar3]) | 1;
            goto code_r0x00014000124c;
          }
          lVar3 = lVar4;
        } while (lVar4 != 4);
        uVar2 = 0;
code_r0x00014000124c:
        if (uVar2 == 0) {
          puVar5 = &UNK_1400063f8;
          uVar7 = 0x20;
          goto code_r0x0001400012d2;
        }
      }
      func_0x000140004916(param_3,0,0);
      lVar3 = func_0x00014000490a(param_3,&bStack_a8,4);
      if (lVar3 != 4) goto code_r0x0001400012f5;
      bVar8 = bStack_a8 < UNK_140006534;
      if (((bStack_a8 != UNK_140006534) ||
          (bVar8 = bStack_a7 < UNK_140006535, bStack_a7 != UNK_140006535)) ||
         (bVar8 = bStack_a6 < UNK_140006536, bStack_a6 != UNK_140006536)) {
        uVar6 = -(uint)bVar8 | 1;
      }
      if ((uVar6 != 0) || (1 < (byte)(cStack_a5 - 1U))) goto code_r0x0001400012f5;
      puVar5 = &UNK_1400063d0;
      uVar7 = 0x21;
    }
  }
code_r0x0001400012d2:
  FUN_140001460(param_1,puVar5,uVar7);
  FUN_140001460(param_2,&UNK_140006504,5);
code_r0x0001400012f5:
  FUN_140004a30(uStack_38 ^ (ulonglong)auStack_c8);
  return;
}

