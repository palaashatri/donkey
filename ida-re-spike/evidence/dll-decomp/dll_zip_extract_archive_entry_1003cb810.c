// requested: zip_extract_archive_entry
// resolved: zip_extract_archive_entry @ 1003cb810


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void zip_extract_archive_entry
               (undefined8 param_1,undefined8 param_2,longlong param_3,uint param_4,
               undefined8 param_5,code *param_6,longlong param_7)

{
  undefined8 uVar1;
  code *pcVar2;
  longlong lVar3;
  undefined1 *puVar4;
  int iVar5;
  uint uVar6;
  longlong lVar7;
  longlong lVar8;
  ulonglong uVar9;
  undefined8 uVar10;
  undefined1 *puVar11;
  undefined1 *puVar12;
  undefined8 auStackX_10 [3];
  undefined1 auStack_80b8 [8];
  byte bStack_80b0;
  undefined1 auStack_8058 [32768];
  ulonglong uStack_58;
  undefined8 uStack_48;
  
                    /* 0x3cb810  1896  zip_extract_archive_entry */
  uStack_48 = &UNK_1003cb82f;
  lVar7 = FUN_1015f0350();
  lVar3 = param_7;
  pcVar2 = param_6;
  uVar10 = param_5;
  lVar7 = -lVar7;
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)(auStack_8058 + lVar7 + 0x8018);
  *(undefined **)((longlong)auStackX_10 + lVar7) = &UNK_100088c50;
  *(undefined **)((longlong)auStackX_10 + lVar7 + 8) = &UNK_1003cb120;
  *(code **)((longlong)auStackX_10 + lVar7 + 0x10) = FUN_1003cb1b0;
  *(undefined **)(auStack_80b8 + lVar7 + 0x80e0) = &UNK_1003cb1a0;
  *(code **)(auStack_80b8 + lVar7 + 33000) = FUN_1003cb140;
  *(code **)(auStack_80b8 + lVar7 + 0x80f0) = is_control_tty;
  *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb8ca;
  lVar8 = FUN_1016192a0(&UNK_10198f3cf,(longlong)auStackX_10 + lVar7);
  puVar12 = auStack_8058 + lVar7 + 0x8018;
  *(longlong *)((longlong)auStackX_10 + lVar7 + -0x10) = lVar8;
  if (lVar8 == 0) goto code_r0x0001003cba3e;
  *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb8fc;
  iVar5 = FUN_101618f60(lVar8,param_2,(param_4 & 0xff ^ 1) + 1);
  puVar12 = auStack_8058 + lVar7 + 0x8018;
  if (iVar5 == 0) {
    *(undefined4 *)(auStack_8058 + lVar7 + 0x8050) = 0;
    *(undefined8 *)(auStack_8058 + lVar7 + 0x8048) = 0;
    *(undefined4 *)(auStack_8058 + lVar7 + 0x8040) = 0;
    *(undefined8 *)(auStack_8058 + lVar7 + 0x8038) = 0;
    uVar1 = *(undefined8 *)((longlong)auStackX_10 + lVar7 + -0x10);
    *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb948;
    iVar5 = FUN_101618d90(uVar1,auStack_80b8,0,0);
    puVar12 = auStack_8058 + lVar7 + 0x8018;
    puVar4 = auStack_8058 + lVar7 + 0x8018;
    if (iVar5 == 0) {
      if ((bStack_80b0 & 1) == 0) {
        uVar1 = *(undefined8 *)((longlong)auStackX_10 + lVar7 + -0x10);
        *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb997;
        iVar5 = FUN_101619300(uVar1);
        puVar11 = auStack_8058 + lVar7 + 0x8018;
      }
      else {
        if (param_3 == 0) {
          if (lVar3 != 0) {
            *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb974;
            FUN_10002cc20(lVar3,&UNK_1019c8af0,param_2);
            puVar12 = auStack_8058 + lVar7 + 0x8018;
          }
          goto code_r0x0001003cba31;
        }
        uVar1 = *(undefined8 *)((longlong)auStackX_10 + lVar7 + -0x10);
        *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb98b;
        iVar5 = FUN_1016195c0(uVar1,param_3);
        puVar11 = auStack_8058 + lVar7 + 0x8018;
      }
      puVar4 = puVar11;
    }
    puVar12 = puVar4;
    if (iVar5 == 0) {
      *(undefined **)(puVar12 + -8) = &UNK_1003cb9d3;
      uVar6 = FUN_101619fc0(*(undefined8 *)(puVar12 + 0x40),auStack_8058,0x8000);
      while (-1 < (int)uVar6) {
        if (uVar6 == 0) {
          *(undefined **)(puVar12 + -8) = &UNK_1003cba93;
          iVar5 = FUN_101618ce0(*(undefined8 *)(puVar12 + 0x40));
          if ((iVar5 == -0x69) && (lVar3 != 0)) {
            *(undefined **)(puVar12 + -8) = &UNK_1003cbaae;
            FUN_10002cc20(lVar3,&UNK_1019c8ba8);
          }
          goto code_r0x0001003cba31;
        }
        *(undefined **)(puVar12 + -8) = &UNK_1003cb9f5;
        uVar9 = (*pcVar2)(uVar10,auStack_8058,(ulonglong)uVar6);
        if (uVar9 != uVar6) {
          if (lVar3 != 0) {
            *(undefined **)(puVar12 + -8) = &UNK_1003cba70;
            uVar10 = qstrerror(0xffffffff);
            *(undefined **)(puVar12 + -8) = &UNK_1003cba82;
            FUN_10002cc20(lVar3,&UNK_1019c8b80,uVar10);
          }
          goto code_r0x0001003cba31;
        }
        *(undefined **)(puVar12 + -8) = &UNK_1003cba0e;
        uVar6 = FUN_101619fc0(*(undefined8 *)(puVar12 + 0x40),auStack_8058,0x8000);
      }
      if (lVar3 != 0) {
        *(undefined **)(puVar12 + -8) = &UNK_1003cba28;
        FUN_10002cc20(lVar3,&UNK_1019c8b60);
      }
    }
    else if (lVar3 != 0) {
      *(undefined **)(puVar12 + -8) = &UNK_1003cb9b4;
      FUN_10002cc20(lVar3,&UNK_1019c8b38,param_2);
    }
  }
  else if (lVar3 != 0) {
    *(undefined **)((longlong)&uStack_48 + lVar7) = &UNK_1003cb919;
    FUN_10002cc20(lVar3,&UNK_1019c8ac8,param_2);
    puVar12 = auStack_8058 + lVar7 + 0x8018;
  }
code_r0x0001003cba31:
  *(undefined **)(puVar12 + -8) = &UNK_1003cba3b;
  FUN_101618c90(*(undefined8 *)(puVar12 + 0x40));
code_r0x0001003cba3e:
  *(undefined **)(puVar12 + -8) = &UNK_1003cba4d;
  FUN_1015efaf0(uStack_58 ^ (ulonglong)puVar12);
  return;
}

