// keyword: decompil  string: 0x14039a3e0
// function: 14003baf0
// decoded function: FUN_14003baf0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_14003baf0(void)

{
  uint6 uVar1;
  undefined8 uVar2;
  undefined1 auVar3 [16];
  char cVar4;
  uint uVar5;
  longlong lVar6;
  longlong *plVar7;
  undefined1 *puVar8;
  undefined **ppuVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  undefined **ppuVar12;
  undefined **ppuVar13;
  undefined1 auStack_148 [32];
  undefined **ppuStack_128;
  uint uStack_120;
  uint uStack_118;
  uint uStack_110;
  undefined4 uStack_108;
  undefined2 uStack_104;
  undefined2 uStack_102;
  longlong lStack_100;
  undefined8 uStack_f8;
  undefined **ppuStack_f0;
  longlong lStack_e8;
  undefined8 uStack_e0;
  undefined **ppuStack_d8;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined4 uStack_c0;
  longlong alStack_b8 [3];
  undefined2 uStack_a0;
  undefined1 uStack_98;
  undefined1 uStack_90;
  longlong alStack_88 [6];
  undefined1 auStack_58 [16];
  undefined8 uStack_48;
  longlong alStack_40 [5];
  
  alStack_40[3] = DAT_140616640 ^ (ulonglong)auStack_148;
  uVar10 = 0;
  uStack_c0 = 0;
  ppuStack_f0 = (undefined **)0x0;
  lStack_e8 = 0;
  uStack_e0 = 0;
  uStack_108 = 0;
  uStack_104 = 0;
  lStack_100 = 0;
  uStack_f8 = 0;
  lVar6 = get_ph();
  cVar4 = FUN_140038c30(&uStack_108,&ppuStack_f0,*(undefined4 *)(lVar6 + 4));
  if (cVar4 != '\0') {
    plVar7 = (longlong *)get_license_manager();
    puVar8 = (undefined1 *)(**(code **)(*plVar7 + 0x50))(plVar7,0,0);
    alStack_b8[0] = 0;
    alStack_b8[1] = 0;
    alStack_b8[2] = 0;
    uStack_a0 = 0;
    uStack_98 = 1;
    uStack_90 = 0;
    alStack_88[0] = 0;
    alStack_88[1] = 0;
    alStack_88[2] = 0;
    alStack_88[3] = 0;
    alStack_88[4] = 0;
    alStack_88[5] = 0;
    auVar3._10_6_ = 0;
    auVar3._0_10_ = auStack_58._6_10_;
    auStack_58 = auVar3 << 0x30;
    auStack_58._8_8_ = 0;
    uStack_48 = 0;
    alStack_40[0] = 0;
    alStack_40[1] = 0;
    alStack_40[2] = 0;
    plVar7 = (longlong *)(**(code **)(*plVar7 + 0x20))(plVar7);
    if (alStack_b8 != plVar7) {
      uVar11 = plVar7[1] - 1;
      if (plVar7[1] == 0) {
        uVar11 = uVar10;
      }
      if (uVar11 == 0) {
        alStack_b8[1] = 0;
      }
      else {
        FUN_140025690(alStack_b8,*plVar7);
      }
    }
    uStack_a0 = (undefined2)plVar7[3];
    uStack_98 = (undefined1)plVar7[4];
    uStack_90 = (undefined1)plVar7[5];
    if (alStack_88 != plVar7 + 6) {
      uVar11 = plVar7[7] - 1;
      if (plVar7[7] == 0) {
        uVar11 = uVar10;
      }
      if (uVar11 == 0) {
        alStack_88[1] = 0;
      }
      else {
        FUN_140025690(alStack_88,plVar7[6]);
      }
    }
    if (alStack_88 + 3 != plVar7 + 9) {
      uVar11 = plVar7[10] - 1;
      if (plVar7[10] == 0) {
        uVar11 = uVar10;
      }
      if (uVar11 == 0) {
        alStack_88[4] = 0;
      }
      else {
        FUN_140025690(alStack_88 + 3,plVar7[9]);
      }
    }
    uVar1 = CONCAT24(uStack_104,uStack_108);
    uVar2 = CONCAT26(uStack_102,uVar1);
    auStack_58._8_8_ = lStack_100;
    auStack_58._0_8_ = uVar2;
    uStack_48 = uStack_f8;
    ppuStack_d8 = (undefined **)0x0;
    lStack_d0 = 0;
    uStack_c8 = 0;
    uStack_118 = (uint)((ulonglong)uVar2 >> 0x20);
    uStack_110 = uStack_118 >> 8 & 0xff;
    uStack_118 = uStack_118 & 0xff;
    uStack_120 = (uint)((ulonglong)uVar2 >> 0x18) & 0xff;
    ppuStack_128._0_4_ = (uint)(uVar1 >> 0x10) & 0xff;
    FUN_140026dc0(&ppuStack_d8,"%02X-%02X%02X-%02X%02X-%02X",(ulonglong)uVar1 & 0xff,
                  ((ulonglong)uVar1 & 0xff00) >> 8);
    ppuVar12 = &PTR_14038bf10;
    if (lStack_d0 != 0) {
      ppuVar12 = ppuStack_d8;
    }
    ppuVar13 = &PTR_14038bf10;
    if (lStack_e8 != 0) {
      ppuVar13 = ppuStack_f0;
    }
    if (puVar8 == (undefined1 *)0x0) {
      ppuVar9 = (undefined **)"<invalid>";
    }
    else {
      uStack_108 = 0;
      uStack_104 = 0;
      uStack_102 = 0;
      lStack_100 = 0;
      uStack_f8 = 0;
      uStack_110 = (uint)(byte)puVar8[5];
      uStack_118 = (uint)(byte)puVar8[4];
      uStack_120 = (uint)(byte)puVar8[3];
      ppuStack_128 = (undefined **)CONCAT44(ppuStack_128._4_4_,(uint)(byte)puVar8[2]);
      FUN_140026dc0(&uStack_108,"%02X-%02X%02X-%02X%02X-%02X",*puVar8,puVar8[1]);
      uVar10 = 1;
      ppuVar9 = &PTR_14038bf10;
      if (lStack_100 != 0) {
        ppuVar9 = (undefined **)CONCAT26(uStack_102,CONCAT24(uStack_104,uStack_108));
      }
    }
    ppuStack_128 = ppuVar12;
    FUN_140026dc0(alStack_40,
                  "Your current license (%s) does not contain a decompiler for %s, which is needed to decompile the current file.\nWe have found a suitable license (%s) on the license server, would you like to switch to it instead?"
                  ,ppuVar9,ppuVar13);
    if ((uVar10 != 0) && (CONCAT26(uStack_102,CONCAT24(uStack_104,uStack_108)) != 0)) {
      lStack_100 = 0;
      qfree();
      uStack_108 = 0;
      uStack_104 = 0;
      uStack_102 = 0;
      uStack_f8 = 0;
    }
    if (ppuStack_d8 != (undefined **)0x0) {
      lStack_d0 = 0;
      qfree();
    }
    uVar5 = FUN_14032f8e0(alStack_b8);
    uVar10 = (ulonglong)uVar5;
    if (alStack_40[0] != 0) {
      alStack_40[1] = 0;
      qfree();
      alStack_40[0] = 0;
      alStack_40[2] = 0;
    }
    if (alStack_88[3] != 0) {
      alStack_88[4] = 0;
      qfree();
      alStack_88[3] = 0;
      alStack_88[5] = 0;
    }
    if (alStack_88[0] != 0) {
      alStack_88[1] = 0;
      qfree();
      alStack_88[0] = 0;
      alStack_88[2] = 0;
    }
    if (alStack_b8[0] != 0) {
      alStack_b8[1] = 0;
      qfree();
      alStack_b8[0] = 0;
      alStack_b8[2] = 0;
    }
  }
  if (ppuStack_f0 != (undefined **)0x0) {
    lStack_e8 = 0;
    qfree();
  }
  return uVar10;
}

