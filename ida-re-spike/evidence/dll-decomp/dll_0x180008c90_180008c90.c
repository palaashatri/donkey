// requested: 0x180008c90
// resolved: FUN_180008c90 @ 180008c90


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_180008c90(longlong param_1)

{
  code *pcVar1;
  bool bVar2;
  int iVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  ushort *puVar7;
  undefined8 uVar8;
  ushort *puVar9;
  ushort *puVar10;
  ulonglong uVar11;
  ushort *puVar12;
  undefined8 uVar13;
  undefined1 auStack_5c8 [32];
  ushort local_598 [2];
  int local_594;
  undefined8 local_590;
  ushort *local_588;
  undefined8 uStack_580;
  undefined8 local_578;
  undefined8 local_570;
  undefined1 local_568 [12];
  int local_55c;
  uint local_558;
  int local_554;
  int local_550;
  int local_54c;
  uint local_548;
  undefined1 local_538 [24];
  short local_520;
  undefined4 local_508;
  uint uStack_504;
  int local_4e8;
  int local_4e0;
  undefined1 local_438 [1024];
  ulonglong local_38;
  
  local_38 = DAT_180011040 ^ (ulonglong)auStack_5c8;
  local_578 = 0;
  local_588 = (ushort *)0x0;
  uStack_580 = 0;
  netnode_check(&local_590,"$ dbg_params",0,0);
  uVar13 = 0x18;
  lVar6 = netnode_supval(local_590,0,&local_588);
  if (lVar6 != 0x18) {
    if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
      interr(0x76ff);
    }
    pcVar1 = (code *)swi(3);
    uVar13 = (*pcVar1)();
    return uVar13;
  }
  cVar4 = (char)local_578;
  bVar2 = false;
  puVar7 = local_588;
  if (local_588 == (ushort *)0x0) {
    uVar13 = 0x400;
    lVar6 = netnode_supstr(local_590,1,local_438);
    if (lVar6 < 1) {
      if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
        interr(0x7700);
      }
      pcVar1 = (code *)swi(3);
      uVar13 = (*pcVar1)();
      return uVar13;
    }
    puVar7 = (ushort *)open_linput(local_438,0);
    if (puVar7 == (ushort *)0x0) {
      puVar9 = (ushort *)0x0;
      if (cVar4 != '\0') {
        uVar8 = qerrstr(0xffffffff);
        puVar9 = (ushort *)FUN_180005550("%s: %s\n",local_438,uVar8,uVar13);
      }
      goto LAB_1800090fb;
    }
    bVar2 = true;
  }
  lVar6 = qlsize(puVar7);
  iVar5 = getinf(5);
  if ((iVar5 == 10) || (iVar5 == 0xb)) {
    uVar8 = find_plugin("dwarf",1);
    run_plugin(uVar8,1);
    if (iVar5 == 10) {
      uVar13 = 0x18;
      local_588 = puVar7;
      netnode_supset(local_590,0,&local_588);
      uVar8 = find_plugin(&DAT_18000d988,1);
      run_plugin(uVar8,4);
    }
LAB_180008e6e:
    local_594 = 0;
    qlseek(puVar7,0,0);
    uVar8 = 2;
    puVar12 = local_598;
    lread(puVar7);
    iVar3 = local_594;
    while (local_594 = iVar3, local_598[0] != 0x4944) {
      puVar9 = (ushort *)(ulonglong)local_598[0];
      if (local_598[0] == 0x4550) {
        FUN_180006090(param_1,puVar7,iVar3,uVar13);
        goto LAB_1800090c4;
      }
      if (local_598[0] == 0x454e) {
        FUN_180005ef0(param_1,puVar7,uVar8,uVar13);
        goto LAB_1800090c4;
      }
      if ((iVar5 != 0xb) &&
         (puVar12 = puVar7, puVar9 = (ushort *)FUN_180005ef0(param_1,puVar7,uVar8,uVar13),
         (char)puVar9 != '\0')) goto LAB_1800090c4;
      if (local_594 != 0) {
LAB_180008fe2:
        if (cVar4 != '\0') {
          puVar9 = (ushort *)
                   FUN_180005550("Cannot find debug info signature\n",puVar12,uVar8,uVar13);
        }
        goto LAB_1800090d6;
      }
      qlseek(puVar7,0x3c,0);
      uVar8 = 4;
      puVar12 = (ushort *)&local_594;
      puVar9 = (ushort *)qlread(puVar7);
      if (((puVar9 != (ushort *)0x4) ||
          (puVar10 = (ushort *)(longlong)local_594, puVar9 = puVar10, local_594 == 0)) ||
         (puVar9 = (ushort *)(lVar6 - 2), puVar12 = puVar10, puVar9 < puVar10)) goto LAB_180008fe2;
      qlseek(puVar7,puVar10,0);
      uVar8 = 2;
      puVar12 = local_598;
      lread(puVar7);
      iVar3 = local_594;
    }
    qlseek(puVar7,(longlong)iVar3,0);
    lread(puVar7,local_568);
    uVar8 = 0;
    uVar13 = 0;
    netnode_check(&local_570,"$ PE header");
    *(undefined8 *)(param_1 + 0x90) = local_570;
    cVar4 = netnode_exist();
    if (cVar4 == '\0') {
      iVar5 = FUN_180001b70(0,
                            "HIDECANCEL\nNo PE header in the database - can\'t check the debug file.\nContinue?"
                            ,uVar13,uVar8);
      if (iVar5 < 1) goto LAB_1800090c4;
      uVar11 = (ulonglong)local_558;
    }
    else {
      uVar13 = 0xf8;
      lVar6 = netnode_valobj(*(undefined8 *)(param_1 + 0x90),local_538);
      if ((lVar6 < 1) || (local_4e0 != local_55c)) {
LAB_180009069:
        iVar5 = FUN_180001b70(0,
                              "HIDECANCEL\nDBG and PE header information mismatch.\nAre you sure that DBG file corresponds to PE file?"
                              ,uVar13,uVar8);
        if (iVar5 < 1) goto LAB_1800090c4;
      }
      else {
        uVar11 = CONCAT44(uStack_504,local_508);
        if (local_520 != 0x20b) {
          uVar11 = (ulonglong)uStack_504;
        }
        if ((uVar11 != local_558) || (local_4e8 != local_554)) goto LAB_180009069;
      }
      uVar11 = netnode_altval(*(undefined8 *)(param_1 + 0x90),0xfffffffffffffffe,0x41);
    }
    *(ulonglong *)(param_1 + 0x98) = uVar11;
    FUN_180005630(param_1,puVar7,(ulonglong)(uint)(local_54c + (local_550 * 5 + 6) * 8 + iVar3),
                  (ulonglong)local_548,'\x01');
  }
  else {
    if ((iVar5 != 0x12) && (iVar5 != 0x19)) goto LAB_180008e6e;
    uVar13 = find_plugin("dwarf",1);
    run_plugin(uVar13,1);
  }
LAB_1800090c4:
  puVar9 = (ushort *)netnode_supdel(local_590,0,0x53);
LAB_1800090d6:
  if (bVar2) {
    puVar9 = (ushort *)close_linput(puVar7);
  }
LAB_1800090fb:
  return CONCAT71((int7)((ulonglong)puVar9 >> 8),1);
}

