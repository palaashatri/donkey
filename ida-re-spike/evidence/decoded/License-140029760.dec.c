// keyword: License  string: 0x14038d070
// function: 140029760
// decoded function: FUN_140029760


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_140029760(longlong param_1,longlong param_2,longlong *param_3,char param_4)

{
  bool bVar1;
  byte bVar2;
  char cVar3;
  char cVar4;
  int iVar5;
  int iVar6;
  ulonglong uVar7;
  longlong *plVar8;
  undefined **ppuVar9;
  longlong lVar10;
  bool bVar11;
  char cVar12;
  longlong lVar13;
  undefined1 *puVar14;
  undefined **ppuVar15;
  char *pcVar16;
  undefined1 auStack_508 [32];
  undefined **ppuStack_4e8;
  undefined **ppuStack_4e0;
  char cStack_4c8;
  undefined **ppuStack_4c0;
  longlong lStack_4b8;
  undefined8 uStack_4b0;
  char cStack_4a8;
  uint uStack_4a4;
  undefined4 uStack_4a0;
  longlong lStack_498;
  undefined **ppuStack_490;
  longlong lStack_488;
  undefined1 auStack_470 [40];
  undefined1 auStack_448 [1024];
  ulonglong uStack_48;
  
  uStack_48 = DAT_140616640 ^ (ulonglong)auStack_508;
  uStack_4a0 = 0;
  lVar10 = param_2;
  lStack_498 = param_2;
  uVar7 = FUN_1403299b0();
  lVar13 = *(longlong *)(param_2 + 0x70);
  if (param_3 != (longlong *)0x0) {
    lVar13 = *param_3;
  }
  pcVar16 = " borrow period";
  if (param_3 == (longlong *)0x0) {
    pcVar16 = &DAT_14038ba63;
  }
  if ((*(longlong *)(param_2 + 0x68) == -1) || (*(longlong *)(param_2 + 0x68) <= (longlong)uVar7)) {
    if (lVar13 == 0) {
      iVar6 = 1;
    }
    else if ((longlong)uVar7 < lVar13 + -0x278d00) {
      iVar6 = 1;
    }
    else if ((longlong)uVar7 < lVar13 + -0x13c680) {
      iVar6 = 2;
    }
    else if ((longlong)uVar7 < lVar13) {
      iVar6 = 3;
    }
    else if ((longlong)uVar7 < lVar13 + 0x13c680) {
      iVar6 = 4;
    }
    else {
      iVar6 = (lVar13 + 0x278d00 <= (longlong)uVar7) + 5;
    }
  }
  else {
    iVar6 = 0;
  }
  bVar11 = false;
  uStack_4a4 = (uint)lVar10 & 0xffffff00;
  if (*(char *)(param_1 + 0xc) == '\0') {
    if ((iVar6 != *(int *)(param_1 + 0x10)) || (*(char *)(param_1 + 0x14) != param_4)) {
      bVar11 = true;
    }
    if ((*(int *)(param_1 + 0x10) == 6) || (*(char *)(param_1 + 0x14) != '\0')) {
      bVar1 = true;
    }
    else {
      bVar1 = false;
    }
    if ((iVar6 == 6) || (param_4 != '\0')) {
      bVar2 = 1;
    }
    else {
      bVar2 = 0;
    }
    if (!bVar1) {
      uStack_4a4 = (uint)bVar2;
    }
  }
  *(int *)(param_1 + 0x10) = iVar6;
  *(char *)(param_1 + 0x14) = param_4;
  iVar5 = reg_int_op("LicensePrevWarnTime",0,0,0);
  if (((longlong)*(int *)(param_1 + 8) + (longlong)iVar5 <= (longlong)uVar7) || (bVar11)) {
    cStack_4c8 = '\x01';
    reg_int_op("LicensePrevWarnTime",1,uVar7 & 0xffffffff,0);
  }
  else {
    cStack_4c8 = '\0';
  }
  cStack_4a8 = *(char *)(param_1 + 0xc);
  if (cStack_4a8 != '\0') {
    *(undefined1 *)(param_1 + 0xc) = 0;
  }
  if ((*(uint *)debug_exref & 0x200) != 0) {
    plVar8 = (longlong *)get_license_manager();
    ppuStack_4e8._0_4_ = 1;
    (**(code **)(*plVar8 + 0x68))(plVar8,auStack_470,0x19,uVar7);
    ppuStack_4e8 = (undefined **)CONCAT44(ppuStack_4e8._4_4_,1);
    (**(code **)(*plVar8 + 0x68))(plVar8,&ppuStack_490,0x19,lVar13);
    if ((*(uint *)debug_exref & 0x200) != 0) {
                    /* WARNING: Could not recover jumptable at 0x000140029991. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      (*(code *)(IMAGE_DOS_HEADER_140000000.e_magic + (uint)(&DAT_140029f24)[iVar6]))
                (IMAGE_DOS_HEADER_140000000.e_magic + (uint)(&DAT_140029f24)[iVar6]);
      return;
    }
  }
  cVar4 = cStack_4a8;
  if ((cStack_4c8 == '\0') && (cStack_4a8 == '\0')) {
    return;
  }
  *(undefined1 *)(param_1 + 0xc) = 0;
  if (iVar6 == 0) {
    ppuStack_4c0 = (undefined **)0x0;
    lStack_4b8 = 0;
    uStack_4b0 = 0;
    uVar7 = (longlong)(*(longlong *)(lStack_498 + 0x68) - uVar7) / 0x15180;
    if (uVar7 == 0) {
      ppuStack_4c0 = (undefined **)qvector_reserve(&ppuStack_4c0,0,9,1);
      lStack_4b8 = 9;
      *ppuStack_4c0 = (undefined *)s_tomorrow_14038d0c8._0_8_;
      *(char *)(ppuStack_4c0 + 1) = '\0';
    }
    else {
      puVar14 = &DAT_14038ba63;
      if (1 < uVar7) {
        puVar14 = &DAT_14038d0b0;
      }
      FUN_140026dc0(&ppuStack_4c0,"in %d day%s",uVar7 & 0xffffffff,puVar14);
    }
    ppuVar15 = &PTR_14038bf10;
    if (lStack_4b8 != 0) {
      ppuVar15 = ppuStack_4c0;
    }
    qsnprintf(auStack_448,0x400,
              "The current license cannot be used yet, it will start %s\nPlease select a different license."
              ,ppuVar15);
    if (ppuStack_4c0 != (undefined **)0x0) {
      lStack_4b8 = 0;
      qfree();
    }
    cVar12 = cStack_4c8;
    FUN_14002b830(param_1,auStack_448,cStack_4c8,cVar4);
  }
  else {
    if ((iVar6 == 2) || (iVar6 == 3)) {
      ppuStack_4c0 = (undefined **)0x0;
      lStack_4b8 = 0;
      uStack_4b0 = 0;
      uVar7 = (longlong)(lVar13 - uVar7) / 0x15180;
      if (uVar7 == 0) {
        ppuStack_4c0 = (undefined **)qvector_reserve(&ppuStack_4c0,0,9,1);
        lStack_4b8 = 9;
        *ppuStack_4c0 = (undefined *)s_tomorrow_14038d0c8._0_8_;
        *(char *)(ppuStack_4c0 + 1) = '\0';
      }
      else {
        puVar14 = &DAT_14038ba63;
        if (1 < uVar7) {
          puVar14 = &DAT_14038d0b0;
        }
        FUN_140026dc0(&ppuStack_4c0,"in %d day%s",uVar7 & 0xffffffff,puVar14);
      }
      ppuStack_4e8 = &PTR_14038bf10;
      if (lStack_4b8 != 0) {
        ppuStack_4e8 = ppuStack_4c0;
      }
      qsnprintf(auStack_448,0x400,
                "This is a reminder that your license%s will expire %s\nTo continue using IDA, make sure you renew on time."
                ,pcVar16);
LAB_140029bb0:
      if (ppuStack_4c0 != (undefined **)0x0) {
        lStack_4b8 = 0;
        qfree();
      }
      cVar12 = cStack_4c8;
      FUN_14002b830(param_1,auStack_448,cStack_4c8,cVar4);
    }
    else if ((iVar6 == 4) || (cVar12 = cStack_4c8, iVar6 == 5)) {
      ppuStack_4c0 = (undefined **)0x0;
      lStack_4b8 = 0;
      uStack_4b0 = 0;
      uVar7 = (longlong)((lVar13 - uVar7) + 0x278d00) / 0x15180;
      if (uVar7 == 0) {
        ppuStack_4c0 = (undefined **)qvector_reserve(&ppuStack_4c0,0,0xf,1);
        lStack_4b8 = 0xf;
        memmove(ppuStack_4c0,"until tomorrow",0xe);
        *(char *)((longlong)ppuStack_4c0 + 0xe) = '\0';
      }
      else {
        puVar14 = &DAT_14038ba63;
        if (1 < uVar7) {
          puVar14 = &DAT_14038d0b0;
        }
        FUN_140026dc0(&ppuStack_4c0,"%d day%s",uVar7 & 0xffffffff,puVar14);
      }
      ppuStack_4e8 = &PTR_14038bf10;
      if (lStack_4b8 != 0) {
        ppuStack_4e8 = ppuStack_4c0;
      }
      ppuStack_4e0 = (undefined **)pcVar16;
      qsnprintf(auStack_448,0x400,
                "This is to inform you that your license%s has expired.\nYou still have %s to renew your license%s, after which IDA will switch to read-only mode."
                ,pcVar16);
      goto LAB_140029bb0;
    }
    if (iVar6 == 6) {
      cVar3 = (char)uStack_4a4;
      goto LAB_140029cbc;
    }
  }
  cVar3 = (char)uStack_4a4;
  if (cVar3 == '\0') {
    return;
  }
LAB_140029cbc:
  ppuVar15 = (undefined **)pcVar16;
  if ((cVar3 != '\0') && (ppuVar15 = (undefined **)" check-out grace period", iVar6 == 6)) {
    ppuVar15 = (undefined **)pcVar16;
  }
  ppuStack_4c0 = (undefined **)0x0;
  lStack_4b8 = 0;
  uStack_4b0 = 0;
  FUN_140026dc0(&ppuStack_4c0,
                "The current license%s has expired, and we are now past the grace period.\nIDA is now working in read-only mode."
                ,ppuVar15);
  if (cVar3 == '\0') {
    ppuVar15 = &PTR_14038bf10;
    if (lStack_4b8 != 0) {
      ppuVar15 = ppuStack_4c0;
    }
    FUN_14002b830(param_1,ppuVar15,cVar12,cVar4);
  }
  else {
    FUN_14002ac20(&ppuStack_490);
    ppuVar9 = &PTR_14038bf10;
    if (lStack_488 != 0) {
      ppuVar9 = ppuStack_490;
    }
    cVar3 = FUN_140189ce0(ppuVar9);
    if (cVar3 == '\0') {
      pcVar16 = 
      "\n\nIDA failed to save your database automatically.\nPlease save the database in a suitable location.\nIf you refuse, you will not be able to save\nthe database until you renew your license%s."
      ;
    }
    else {
      ppuVar15 = &PTR_14038bf10;
      if (lStack_488 != 0) {
        ppuVar15 = ppuStack_490;
      }
      pcVar16 = "\n\nIDA has saved your database to:\n%s";
    }
    FUN_140028e60(&ppuStack_4c0,pcVar16,ppuVar15);
    ppuVar15 = &PTR_14038bf10;
    if (lStack_4b8 != 0) {
      ppuVar15 = ppuStack_4c0;
    }
    FUN_14002b830(param_1,ppuVar15,cVar12,cVar4);
    if (cVar3 == '\0') {
      do {
        cVar4 = FUN_140189ce0(0);
        if (cVar4 != '\0') break;
        iVar6 = FUN_140025640(1,
                              "HIDECANCEL\nYour database is not saved.\nDo you want to save your database?"
                             );
      } while (iVar6 == 1);
    }
    if (ppuStack_490 != (undefined **)0x0) {
      lStack_488 = 0;
      qfree();
    }
  }
  if (ppuStack_4c0 != (undefined **)0x0) {
    lStack_4b8 = 0;
    qfree();
  }
  return;
}

