// requested: qstr2user
// resolved: qstr2user @ 100425ce0


/* WARNING: Removing unreachable block (ram,0x000100425bab) */
/* WARNING: Removing unreachable block (ram,0x000100425bb9) */
/* WARNING: Removing unreachable block (ram,0x000100425bbd) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qstr2user(longlong *param_1,byte *param_2,int param_3)

{
  byte bVar1;
  char cVar2;
  uint uVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  byte *pbVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong lVar10;
  undefined1 auStack_98 [32];
  byte *pbStack_78;
  byte *pbStack_70;
  byte abStack_68 [16];
  ulonglong uStack_58;
  
                    /* 0x425ce0  1429  qstr2user */
  uVar9 = (ulonglong)param_3;
  param_1[1] = 0;
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  pbStack_70 = param_2;
  if (uVar9 == 0xffffffffffffffff) {
    uVar9 = func_0x0001015f0e20(param_2);
  }
  uVar8 = 0xffffffffffffffff;
  if (uVar9 < 0x8000000000000000) {
    uVar8 = uVar9;
  }
  if ((ulonglong)param_1[2] < uVar8 + 0x10) {
    lVar5 = qvector_reserve(param_1,*param_1,uVar8 + 0x10,1);
    *param_1 = lVar5;
  }
  pbStack_78 = param_2;
  if (0 < (longlong)uVar9) {
    do {
      pbVar7 = pbStack_78;
      uVar3 = get_utf8_char(&pbStack_78);
      if ((uVar3 + 1 & 0xfffffffe) == 0) {
        uVar3 = (uint)*pbStack_78;
        pbStack_78 = pbStack_78 + 1;
      }
      switch(uVar3) {
      case 7:
        abStack_68[1] = 0x61;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 8:
        abStack_68[1] = 0x62;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 9:
        abStack_68[1] = 0x74;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 10:
        abStack_68[1] = 0x6e;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 0xb:
        abStack_68[1] = 0x76;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 0xc:
        abStack_68[1] = 0x66;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 0xd:
        abStack_68[1] = 0x72;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      default:
        cVar2 = is_cp_graphical(uVar3);
        if (cVar2 == '\0') {
          lVar5 = 0;
          if (pbVar7 < pbStack_78) {
            do {
              bVar1 = *pbVar7;
              pbVar7 = pbVar7 + 1;
              iVar4 = qsnprintf(abStack_68 + lVar5,0x10 - lVar5,&UNK_10198c244,bVar1);
              lVar5 = lVar5 + iVar4;
            } while (pbVar7 < pbStack_78);
          }
          break;
        }
        lVar5 = (longlong)pbStack_78 - (longlong)pbVar7;
        goto code_r0x000100425ba6;
      case 0x22:
        abStack_68[1] = 0x22;
        lVar5 = 2;
        abStack_68[0] = 0x5c;
        break;
      case 0x5c:
        abStack_68[1] = 0x5c;
        abStack_68[0] = 0x5c;
        lVar5 = 2;
      }
      pbVar7 = abStack_68;
code_r0x000100425ba6:
      lVar10 = param_1[1] + -1;
      if (param_1[1] == 0) {
        lVar10 = 0;
      }
      uVar8 = lVar10 + lVar5 + 1;
      if ((ulonglong)param_1[2] < uVar8) {
        lVar6 = qvector_reserve(param_1,*param_1,uVar8,1);
        *param_1 = lVar6;
      }
      param_1[1] = uVar8;
      *(undefined1 *)(lVar10 + lVar5 + *param_1) = 0;
      func_0x0001015f0dc6(*param_1 + lVar10,pbVar7,lVar5);
    } while ((longlong)pbStack_78 - (longlong)pbStack_70 < (longlong)uVar9);
  }
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_98);
  return;
}

