// requested: get_ida_subdirs
// resolved: get_ida_subdirs @ 1003b6420


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_ida_subdirs(longlong param_1,longlong param_2,uint param_3)

{
  char cVar1;
  int iVar2;
  undefined8 uVar3;
  undefined8 uVar4;
  longlong *plVar5;
  uint uVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined *puVar9;
  undefined1 auStack_1a8 [32];
  undefined8 uStack_188;
  undefined8 uStack_180;
  uint uStack_178;
  undefined4 uStack_174;
  undefined *puStack_170;
  longlong lStack_168;
  undefined8 uStack_160;
  undefined1 auStack_158 [272];
  ulonglong uStack_48;
  
                    /* 0x3b6420  646  get_ida_subdirs */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_1a8;
  uStack_174 = *(undefined4 *)(param_1 + 8);
  uVar3 = 0;
  if ((param_3 & 1) != 0) {
    uVar3 = get_idp_name(auStack_158,0x104);
  }
  uVar6 = param_3 & 2;
  uStack_178 = uVar6;
  if ((param_3 & 2) != 0) {
    uVar4 = idadir(param_2);
    uStack_188 = 0;
    FUN_1003b56d0(param_1,param_3,uVar4,uVar3);
  }
  plVar5 = (longlong *)FUN_1003b61b0();
  uVar8 = 0;
  if (plVar5[1] != 0) {
    lVar7 = 0;
    do {
      puVar9 = &UNK_10198c24b;
      if (*(longlong *)(lVar7 + 8 + *plVar5) != 0) {
        puVar9 = *(undefined **)(lVar7 + *plVar5);
      }
      uStack_180 = 0;
      uStack_188 = uVar3;
      FUN_1003b56d0(param_1,param_3,puVar9,param_2);
      uVar8 = uVar8 + 1;
      lVar7 = lVar7 + 0x18;
    } while (uVar8 < (ulonglong)plVar5[1]);
    uVar6 = uStack_178;
  }
  if (param_2 != 0) {
    iVar2 = func_0x0001015f0e32(param_2,&UNK_1019ae0e4);
    if (iVar2 == 0) {
      puVar9 = &UNK_1019c7f88;
    }
    else {
      iVar2 = func_0x0001015f0e32(param_2,&UNK_1019bb71c);
      if (iVar2 == 0) {
        puVar9 = &UNK_1019c7f90;
      }
      else {
        iVar2 = func_0x0001015f0e32(param_2,&UNK_1019ae35c);
        if (iVar2 == 0) {
          puVar9 = &UNK_1019c7f98;
        }
        else {
          iVar2 = func_0x0001015f0e32(param_2,&UNK_1019b39e8);
          puVar9 = (undefined *)0x0;
          if (iVar2 == 0) {
            puVar9 = &UNK_1019c7fa0;
          }
        }
      }
    }
    puStack_170 = (undefined *)0x0;
    lStack_168 = 0;
    uStack_160 = 0;
    if ((puVar9 != (undefined *)0x0) && (cVar1 = qgetenv(puVar9,&puStack_170), cVar1 != '\0')) {
      puVar9 = &UNK_10198c24b;
      if (lStack_168 != 0) {
        puVar9 = puStack_170;
      }
      uStack_188 = 0;
      FUN_1003b56d0(param_1,param_3,puVar9,uVar3);
    }
    if (puStack_170 != (undefined *)0x0) {
      lStack_168 = 0;
      func_0x0001003afc60(puStack_170);
    }
  }
  if (uVar6 == 0) {
    uVar4 = idadir(param_2);
    uStack_188 = 0;
    FUN_1003b56d0(param_1,param_3,uVar4,uVar3);
  }
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_1a8);
  return;
}

