// requested: ea2str
// resolved: ea2str @ 1000e3cb0


undefined1 * ea2str(undefined1 *param_1,longlong param_2,ulonglong param_3)

{
  undefined8 *puVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  undefined1 *puVar9;
  undefined1 *puVar10;
  ulonglong uVar11;
  undefined *puVar12;
  ulonglong uVar13;
  undefined *puStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  
                    /* 0xe3cb0  381  ea2str */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  puVar10 = param_1 + param_2;
  if (param_1 < puVar10) {
    param_3 = param_3 & *(ulonglong *)(puVar1[3] + 0x10);
    lVar5 = FUN_10013ab00(puVar1 + 0xa7,param_3);
    if (lVar5 == 0) {
      *param_1 = 0x30;
      puVar9 = param_1 + 1;
      if (puVar10 <= puVar9) {
        puVar9 = puVar10 + -1;
        *puVar9 = 0;
        if (puVar10 <= puVar9) goto code_r0x0001000e3a57;
      }
      *puVar9 = 0x3a;
      puVar9 = puVar9 + 1;
      if (puVar10 <= puVar9) {
        puVar9 = puVar10 + -1;
        *puVar9 = 0;
      }
      if (*(int *)(puVar1[3] + 0x18) == 8) {
        iVar4 = 8;
      }
      else {
        iVar4 = 2;
        if ((*(uint *)(puVar1[2] + 8) & 0x2002) != 0) {
          iVar4 = 4;
        }
      }
    }
    else {
      lVar6 = func_0x0001000844f0(lVar5);
      uVar13 = lVar6 * 0x10;
      uVar8 = *(ulonglong *)(puVar1[3] + 0x10);
      uVar11 = uVar13;
      if (uVar13 == uVar8) {
        uVar11 = 0xffffffffffffffff;
      }
      uVar7 = uVar8 & uVar13;
      if (uVar11 == 0xffffffffffffffff) {
        uVar7 = uVar13;
      }
      param_3 = param_3 - uVar7 & uVar8;
      uVar8 = FUN_1001da070(*puVar1,0x30);
      puVar9 = param_1;
      if ((uVar8 & 1) != 0) {
        cVar3 = FUN_1001da1c0(*puVar1,0x2c,0x40);
        if (cVar3 == '\0') {
          lVar6 = b2a64(param_1,param_2,lVar6,2,0);
          puVar9 = param_1 + lVar6;
        }
        else {
          puStack_48 = (undefined *)0x0;
          lStack_40 = 0;
          uStack_38 = 0;
          FUN_100081510(puVar1,&puStack_48,lVar5,0);
          puVar12 = &UNK_10198c24b;
          if (lStack_40 != 0) {
            puVar12 = puStack_48;
          }
          puVar9 = (undefined1 *)qstpncpy(param_1,puVar12,param_2);
          if (puStack_48 != (undefined *)0x0) {
            lStack_40 = 0;
            func_0x0001003afc60();
            puStack_48 = (undefined *)0x0;
            uStack_38 = 0;
          }
        }
        if (puVar10 <= puVar9) {
code_r0x0001000e3a57:
          if (under_debugger == '\0') {
            interr(0x206);
            pcVar2 = (code *)swi(3);
            puVar10 = (undefined1 *)(*pcVar2)();
            return puVar10;
          }
          pcVar2 = (code *)swi(3);
          puVar10 = (undefined1 *)(*pcVar2)();
          return puVar10;
        }
        *puVar9 = 0x3a;
        puVar9 = puVar9 + 1;
        if (puVar10 <= puVar9) {
          puVar9 = puVar10 + -1;
          *puVar9 = 0;
        }
      }
      iVar4 = 1 << (*(char *)(lVar5 + 0x2b) + 4U & 0x1f);
      iVar4 = (int)(iVar4 + (iVar4 >> 0x1f & 7U)) >> 3;
    }
    lVar5 = b2a64(puVar9,(longlong)puVar10 - (longlong)puVar9,param_3,iVar4,0);
    puVar9 = puVar9 + (lVar5 - (longlong)param_1);
  }
  else {
    puVar9 = (undefined1 *)0x0;
  }
  return puVar9;
}

