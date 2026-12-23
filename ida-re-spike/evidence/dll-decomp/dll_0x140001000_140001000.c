// requested: 0x140001000
// resolved: FUN_140001000 @ 140001000


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140001000(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  int iVar1;
  longlong lVar2;
  uint *puVar3;
  undefined *puVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  undefined1 auStack_c8 [32];
  undefined4 uStack_a8;
  uint auStack_a4 [31];
  ulonglong uStack_28;
  
  uStack_28 = _DAT_140006040 ^ (ulonglong)auStack_c8;
  func_0x000140002a42(param_3,0,0);
  lVar2 = func_0x000140002a36(param_3,&uStack_a8,0x80);
  if (lVar2 == 0x80) {
    uVar9 = 0;
    uVar10 = 0;
    uVar11 = 0;
    uVar12 = 0;
    uVar5 = 0;
    uVar6 = 0;
    uVar7 = 0;
    uVar8 = 0;
    lVar2 = 4;
    puVar3 = &uStack_a8;
    do {
      uVar9 = uVar9 ^ *puVar3;
      uVar10 = uVar10 ^ puVar3[1];
      uVar11 = uVar11 ^ puVar3[2];
      uVar12 = uVar12 ^ puVar3[3];
      uVar5 = uVar5 ^ puVar3[4];
      uVar6 = uVar6 ^ puVar3[5];
      uVar7 = uVar7 ^ puVar3[6];
      uVar8 = uVar8 ^ puVar3[7];
      lVar2 = lVar2 + -1;
      puVar3 = puVar3 + 8;
    } while (lVar2 != 0);
    if ((uVar5 ^ uVar9 ^ uVar7 ^ uVar11) == (uVar6 ^ uVar10 ^ uVar8 ^ uVar12)) {
      func_0x000140002800(&uStack_a8);
      iVar1 = (int)uStack_a8._2_2_;
      if (iVar1 < 0x61a) {
        if (iVar1 == 0x619) {
          puVar4 = &UNK_140004420;
        }
        else {
          switch(iVar1) {
          case 0x104:
            puVar4 = &UNK_140004370;
            break;
          default:
            goto code_r0x000140001163;
          case 0x106:
            puVar4 = &UNK_140004388;
            break;
          case 0x107:
            puVar4 = &UNK_140004398;
            break;
          case 0x108:
            puVar4 = &UNK_1400043b8;
            break;
          case 0x10b:
            puVar4 = &UNK_1400043d0;
            break;
          case 0x10d:
            puVar4 = &UNK_1400043f8;
            break;
          case 0x10e:
            puVar4 = &UNK_140004410;
          }
        }
        FUN_140002670(param_1,&UNK_140004438,puVar4);
        FUN_140001750(param_2,&UNK_140004448,4);
        goto code_r0x000140001165;
      }
    }
  }
code_r0x000140001163:
code_r0x000140001165:
  FUN_140002b40(uStack_28 ^ (ulonglong)auStack_c8);
  return;
}

