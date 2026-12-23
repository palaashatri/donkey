// requested: append_argloc
// resolved: append_argloc @ 100260ef0


undefined1 append_argloc(longlong param_1,int *param_2)

{
  ushort uVar1;
  ushort uVar2;
  int iVar3;
  longlong *plVar4;
  undefined8 *puVar5;
  code *pcVar6;
  char cVar7;
  undefined1 uVar8;
  ulonglong uVar9;
  longlong lVar10;
  uint uVar11;
  longlong lVar12;
  uint uVar13;
  longlong lVar14;
  
  cVar7 = FUN_10025f330(param_2);
  if (cVar7 != '\0') {
    uVar9 = 0x100000000;
    switch(*param_2) {
    case 0:
    case 2:
    case 5:
    case 6:
      break;
    case 1:
      if (*(longlong *)(param_2 + 2) == 0) {
        FUN_10002e830(param_1,&UNK_100000080);
        return true;
      }
      break;
    case 3:
      uVar1 = *(ushort *)(param_2 + 2);
      uVar9 = (ulonglong)uVar1;
      if ((uVar1 < 0x7f) && ((param_2[2] & 0xffff0000U) == 0)) {
        FUN_10002e830(param_1,CONCAT11((char)(uVar1 >> 8),(char)uVar1 + '\x01'));
        return true;
      }
      break;
    case 4:
      uVar1 = *(ushort *)(param_2 + 2);
      uVar9 = (ulonglong)uVar1;
      uVar2 = *(ushort *)((longlong)param_2 + 10);
      if ((uVar1 < 0x7f) && (uVar2 < 0x7f)) {
        FUN_10002e830(param_1,CONCAT11((char)(uVar1 >> 8),(char)uVar1 + '\x01') | 0x80);
        FUN_10002e830(param_1,uVar2 + 1);
        return true;
      }
      break;
    default:
      if (under_debugger == '\0') {
        interr(1099);
        pcVar6 = (code *)swi(3);
        uVar8 = (*pcVar6)();
        return uVar8;
      }
      pcVar6 = (code *)swi(3);
      uVar8 = (*pcVar6)();
      return uVar8;
    }
    FUN_10002e830(param_1,CONCAT71((int7)(uVar9 >> 8),0xff));
    iVar3 = *param_2;
    if (iVar3 == 0) {
      if (param_1 != 0) {
        FUN_10002e830(param_1,0x41);
      }
      return true;
    }
    if (iVar3 == 2) {
      plVar4 = *(longlong **)(param_2 + 2);
      uVar11 = *(uint *)(plVar4 + 1);
      if ((int)uVar11 < 0x80) {
        if ((param_1 != 0) && ((uVar11 | 0x80) < 0x7fff)) {
          uVar13 = (uVar11 | 0x80) + 1;
          if (0x7f < (int)uVar13) {
            FUN_10002e830(param_1,(byte)uVar13 | 0x80);
            uVar13 = uVar13 >> 7;
          }
          FUN_10002e830(param_1,uVar13 & 0xff);
        }
        if ((int)uVar11 < 1) {
          return true;
        }
        lVar12 = 0;
        lVar14 = 0;
        while( true ) {
          lVar10 = *plVar4 + lVar14;
          cVar7 = FUN_100260700(param_1,lVar10);
          if (((cVar7 == '\0') || (param_1 == 0)) || (0x7ffe < *(ushort *)(lVar10 + 0x10))) break;
          uVar13 = *(ushort *)(lVar10 + 0x10) + 1;
          if (0x7f < uVar13) {
            FUN_10002e830(param_1,(byte)uVar13 | 0x80);
            uVar13 = uVar13 >> 7;
          }
          FUN_10002e830(param_1,uVar13 & 0xff);
          cVar7 = FUN_100260b20(param_1,*(undefined2 *)(lVar10 + 0x12));
          if (cVar7 == '\0') {
            return false;
          }
          lVar12 = lVar12 + 1;
          lVar14 = lVar14 + 0x18;
          if ((int)uVar11 <= lVar12) {
            return true;
          }
        }
      }
    }
    else {
      uVar11 = iVar3 - 1U | 0x20;
      if ((param_1 != 0) && (uVar11 < 0x7fff)) {
        uVar11 = uVar11 + 1;
        if (0x7f < (int)uVar11) {
          FUN_10002e830(param_1,(byte)uVar11 | 0x80);
          uVar11 = uVar11 >> 7;
        }
        FUN_10002e830(param_1,uVar11 & 0xff);
      }
      iVar3 = *param_2;
      if (iVar3 == 1) {
code_r0x000100260a11:
        cVar7 = FUN_100260eb0(param_1,*(undefined8 *)(param_2 + 2));
        return cVar7 != '\0';
      }
      if ((iVar3 == 3) || (iVar3 == 4)) {
        if ((param_1 != 0) && (*(ushort *)(param_2 + 2) < 0x7fff)) {
          uVar11 = *(ushort *)(param_2 + 2) + 1;
          if (0x7f < uVar11) {
            FUN_10002e830(param_1,(byte)uVar11 | 0x80);
            uVar11 = uVar11 >> 7;
          }
          FUN_10002e830(param_1,uVar11 & 0xff);
          if (*(ushort *)((longlong)param_2 + 10) < 0x7fff) {
            uVar11 = *(ushort *)((longlong)param_2 + 10) + 1;
            if (0x7f < uVar11) {
              FUN_10002e830(param_1,(byte)uVar11 | 0x80);
              uVar11 = uVar11 >> 7;
            }
            FUN_10002e830(param_1,uVar11 & 0xff);
            return true;
          }
        }
      }
      else {
        if (iVar3 != 5) {
          if (iVar3 != 6) {
            if (under_debugger == '\0') {
              interr(0x44c);
              pcVar6 = (code *)swi(3);
              uVar8 = (*pcVar6)();
              return uVar8;
            }
            pcVar6 = (code *)swi(3);
            uVar8 = (*pcVar6)();
            return uVar8;
          }
          goto code_r0x000100260a11;
        }
        puVar5 = *(undefined8 **)(param_2 + 2);
        if ((param_1 != 0) && (uVar11 = *(uint *)(puVar5 + 1), uVar11 < 0x7fff)) {
          uVar11 = uVar11 + 1;
          if (0x7f < (int)uVar11) {
            FUN_10002e830(param_1,(byte)uVar11 | 0x80);
            uVar11 = uVar11 >> 7;
          }
          FUN_10002e830(param_1,uVar11 & 0xff);
          cVar7 = FUN_100260eb0(param_1,*puVar5);
          if (cVar7 != '\0') {
            return true;
          }
        }
      }
    }
  }
  return false;
}

