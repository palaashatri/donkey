// requested: dbg_save_exceptions
// resolved: dbg_save_exceptions @ 100179e20


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void dbg_save_exceptions(undefined8 *param_1)

{
  code *pcVar1;
  longlong lVar2;
  ulonglong uVar3;
  undefined8 *puVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  undefined *puVar7;
  undefined8 uVar8;
  undefined4 *puVar9;
  undefined4 *puVar10;
  undefined1 auStack_b8 [32];
  undefined4 uStack_98;
  longlong lStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  undefined8 uStack_70;
  longlong lStack_68;
  undefined1 auStack_60 [5];
  undefined1 auStack_5b [3];
  undefined1 auStack_58 [5];
  undefined1 auStack_53 [3];
  undefined1 auStack_50 [5];
  undefined1 auStack_4b [3];
  undefined1 auStack_48 [5];
  undefined1 auStack_43 [3];
  ulonglong uStack_40;
  
                    /* 0x179e20  258  dbg_save_exceptions */
  uVar8 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  lStack_68 = 0;
  lStack_88 = 0;
  uStack_80 = 0;
  uStack_78 = 0;
  uStack_70 = uVar8;
  FUN_10004bdc0(&lStack_88,*(uint *)(param_1 + 1) | 0x80000000);
  puVar9 = (undefined4 *)*param_1;
  puVar10 = puVar9 + param_1[1] * 0xe;
  lVar2 = 0;
  if (puVar9 != puVar10) {
    do {
      lVar2 = pack_dd(auStack_60,auStack_5b,*puVar9);
      uVar3 = uStack_80;
      lVar2 = lVar2 - (longlong)auStack_60;
      if (lVar2 != 0) {
        uVar5 = lVar2 + uStack_80;
        if (uVar5 < uStack_80) {
          uVar5 = 0x7fffffffffffffff;
        }
        if (uStack_80 < uVar5) {
          if (uStack_78 < uVar5) {
            lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar5,1);
          }
          func_0x0001015f0dcc(lStack_88 + uStack_80,0,uVar5 - uStack_80);
          uStack_80 = uVar5;
        }
        else if ((uVar5 != uStack_80) && (uVar5 < uStack_80)) {
          uStack_80 = uVar5;
        }
        func_0x0001015f0de4(lStack_88 + uVar3,auStack_60,lVar2);
      }
      lVar2 = pack_dd(auStack_58,auStack_53,puVar9[1]);
      uVar3 = uStack_80;
      lVar2 = lVar2 - (longlong)auStack_58;
      if (lVar2 != 0) {
        uVar5 = lVar2 + uStack_80;
        if (uVar5 < uStack_80) {
          uVar5 = 0x7fffffffffffffff;
        }
        if (uStack_80 < uVar5) {
          if (uStack_78 < uVar5) {
            lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar5,1);
          }
          func_0x0001015f0dcc(lStack_88 + uStack_80,0,uVar5 - uStack_80);
          uStack_80 = uVar5;
        }
        else if ((uVar5 != uStack_80) && (uVar5 < uStack_80)) {
          uStack_80 = uVar5;
        }
        func_0x0001015f0de4(lStack_88 + uVar3,auStack_58,lVar2);
      }
      if (*(longlong *)(puVar9 + 4) == 0) {
        puVar7 = &UNK_10198c24b;
      }
      else {
        puVar7 = &UNK_10198f3cf;
        if (*(undefined **)(puVar9 + 2) != (undefined *)0x0) {
          puVar7 = *(undefined **)(puVar9 + 2);
        }
      }
      uVar3 = func_0x0001015f0e20(puVar7);
      if (0xffffffff < uVar3) {
code_r0x0001001750ce:
        if (under_debugger == '\0') {
          interr(4);
          pcVar1 = (code *)swi(3);
          (*pcVar1)();
          return;
        }
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      lVar2 = pack_dd(auStack_50,auStack_4b,uVar3 & 0xffffffff);
      uVar5 = uStack_80;
      lVar2 = lVar2 - (longlong)auStack_50;
      if (lVar2 != 0) {
        uVar6 = lVar2 + uStack_80;
        if (uVar6 < uStack_80) {
          uVar6 = 0x7fffffffffffffff;
        }
        if (uStack_80 < uVar6) {
          if (uStack_78 < uVar6) {
            lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar6,1);
          }
          func_0x0001015f0dcc(lStack_88 + uStack_80,0,uVar6 - uStack_80);
          uStack_80 = uVar6;
        }
        else if ((uVar6 != uStack_80) && (uVar6 < uStack_80)) {
          uStack_80 = uVar6;
        }
        func_0x0001015f0de4(lStack_88 + uVar5,auStack_50,lVar2);
      }
      uVar5 = uStack_80;
      if (uVar3 != 0) {
        uVar6 = uStack_80 + uVar3;
        if (uVar6 < uStack_80) {
          uVar6 = 0x7fffffffffffffff;
        }
        if (uStack_80 < uVar6) {
          if (uStack_78 < uVar6) {
            lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar6,1);
          }
          func_0x0001015f0dcc(lStack_88 + uStack_80,0,uVar6 - uStack_80);
          uStack_80 = uVar6;
        }
        else if ((uVar6 != uStack_80) && (uVar6 < uStack_80)) {
          uStack_80 = uVar6;
        }
        func_0x0001015f0de4(lStack_88 + uVar5,puVar7,uVar3);
      }
      if (*(longlong *)(puVar9 + 10) == 0) {
        puVar7 = &UNK_10198c24b;
      }
      else {
        puVar7 = &UNK_10198f3cf;
        if (*(undefined **)(puVar9 + 8) != (undefined *)0x0) {
          puVar7 = *(undefined **)(puVar9 + 8);
        }
      }
      uVar3 = func_0x0001015f0e20(puVar7);
      if (0xffffffff < uVar3) goto code_r0x0001001750ce;
      lVar2 = pack_dd(auStack_48,auStack_43,uVar3 & 0xffffffff);
      uVar5 = uStack_80;
      lVar2 = lVar2 - (longlong)auStack_48;
      if (lVar2 != 0) {
        uVar6 = lVar2 + uStack_80;
        if (uVar6 < uStack_80) {
          uVar6 = 0x7fffffffffffffff;
        }
        if (uStack_80 < uVar6) {
          if (uStack_78 < uVar6) {
            lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar6,1);
          }
          func_0x0001015f0dcc(lStack_88 + uStack_80,0,uVar6 - uStack_80);
          uStack_80 = uVar6;
        }
        else if ((uVar6 != uStack_80) && (uVar6 < uStack_80)) {
          uStack_80 = uVar6;
        }
        func_0x0001015f0de4(lStack_88 + uVar5,auStack_48,lVar2);
      }
      uVar5 = uStack_80;
      if (uVar3 != 0) {
        uVar6 = uVar3 + uStack_80;
        if (uVar6 < uStack_80) {
          uVar6 = 0x7fffffffffffffff;
        }
        if (uStack_80 < uVar6) {
          if (uStack_78 < uVar6) {
            lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar6,1);
          }
          func_0x0001015f0dcc(lStack_88 + uStack_80,0,uVar6 - uStack_80);
          uStack_80 = uVar6;
        }
        else if ((uVar6 != uStack_80) && (uVar6 < uStack_80)) {
          uStack_80 = uVar6;
        }
        func_0x0001015f0de4(lStack_88 + uVar5,puVar7,uVar3);
      }
      puVar9 = puVar9 + 0xe;
    } while (puVar9 != puVar10);
    uVar8 = uStack_70;
    lVar2 = lStack_68;
  }
  if (lVar2 == 0) {
    puVar4 = (undefined8 *)FUN_1001746a0(uVar8,&lStack_68);
  }
  else {
    netnode_check(&uStack_70,lVar2,0,0);
    puVar4 = &uStack_70;
  }
  uStack_98 = 0x45;
  netnode_setblob(*puVar4,lStack_88,uStack_80,0);
  if (lStack_88 != 0) {
    uStack_80 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_b8);
  return;
}

