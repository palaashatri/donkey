// requested: convert_encoding
// resolved: convert_encoding @ 1003b2bd0


/* WARNING: Removing unreachable block (ram,0x0001003d305a) */
/* WARNING: Removing unreachable block (ram,0x0001003d309b) */
/* WARNING: Removing unreachable block (ram,0x0001003d30a6) */
/* WARNING: Removing unreachable block (ram,0x0001003d30b5) */
/* WARNING: Removing unreachable block (ram,0x0001003d30cd) */
/* WARNING: Removing unreachable block (ram,0x0001003d30fd) */
/* WARNING: Removing unreachable block (ram,0x0001003d3108) */
/* WARNING: Removing unreachable block (ram,0x0001003d3111) */
/* WARNING: Removing unreachable block (ram,0x0001003d3125) */
/* WARNING: Removing unreachable block (ram,0x0001003d314e) */
/* WARNING: Removing unreachable block (ram,0x0001003d315a) */
/* WARNING: Removing unreachable block (ram,0x0001003d3164) */
/* WARNING: Removing unreachable block (ram,0x0001003d3178) */
/* WARNING: Removing unreachable block (ram,0x0001003d31a5) */
/* WARNING: Removing unreachable block (ram,0x0001003d31b1) */
/* WARNING: Removing unreachable block (ram,0x0001003d31bb) */
/* WARNING: Removing unreachable block (ram,0x0001003d31cf) */
/* WARNING: Removing unreachable block (ram,0x0001003d3200) */
/* WARNING: Removing unreachable block (ram,0x0001003d320c) */
/* WARNING: Removing unreachable block (ram,0x0001003d3216) */
/* WARNING: Removing unreachable block (ram,0x0001003d322a) */
/* WARNING: Removing unreachable block (ram,0x0001003d3253) */
/* WARNING: Removing unreachable block (ram,0x0001003d325f) */
/* WARNING: Removing unreachable block (ram,0x0001003d3269) */
/* WARNING: Removing unreachable block (ram,0x0001003d327d) */
/* WARNING: Removing unreachable block (ram,0x0001003d2ff5) */
/* WARNING: Removing unreachable block (ram,0x0001003d3000) */
/* WARNING: Removing unreachable block (ram,0x0001003d3004) */
/* WARNING: Removing unreachable block (ram,0x0001003d303c) */
/* WARNING: Removing unreachable block (ram,0x0001003d303e) */
/* WARNING: Removing unreachable block (ram,0x0001003d3009) */
/* WARNING: Removing unreachable block (ram,0x0001003d300f) */
/* WARNING: Removing unreachable block (ram,0x0001003d3026) */
/* WARNING: Removing unreachable block (ram,0x0001003d3040) */
/* WARNING: Removing unreachable block (ram,0x0001003d3044) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong convert_encoding(longlong *param_1,char *param_2,char *param_3,byte *param_4,
                         undefined *param_5,uint param_6)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  ulonglong uVar4;
  code *pcVar5;
  char cVar6;
  int iVar7;
  undefined8 *puVar8;
  longlong lVar9;
  int *piVar10;
  longlong lVar11;
  undefined4 *puVar12;
  ushort uVar13;
  undefined *puVar14;
  byte *pbVar15;
  undefined *puVar16;
  byte *pbVar17;
  ulonglong uVar18;
  undefined *puVar19;
  longlong lVar20;
  undefined1 auStackY_f423d [999909];
  undefined *puStack_48;
  undefined *puStack_40;
  undefined *puStack_38;
  undefined8 uStack_30;
  
                    /* 0x3b2bd0  202  convert_encoding */
  if (param_2 != (char *)0x0) {
    if ((*param_2 == 'M') && (iVar7 = func_0x0001015f0e32(param_2,&UNK_1019a4eb8), iVar7 == 0)) {
      if ((param_3 == (char *)0x0) ||
         ((*param_3 != UNK_1019a4cf0 ||
          (iVar7 = func_0x0001015f0e32(param_3,&UNK_1019a4cf0), iVar7 != 0)))) {
        puStack_48 = (undefined *)0x0;
        puStack_40 = (undefined *)0x0;
        puStack_38 = (undefined *)0x0;
        pbVar17 = param_4 + (longlong)param_5;
        do {
          if (pbVar17 <= param_4) {
            puVar16 = puStack_40 + -1;
            if (puStack_40 == (undefined *)0x0) {
              puVar16 = (undefined *)0x0;
            }
            puVar19 = &UNK_10198c24b;
            if (puStack_40 != (undefined *)0x0) {
              puVar19 = puStack_48;
            }
            lVar11 = convert_encoding(param_1,&UNK_10198c218,param_3,puVar19,puVar16,param_6);
code_r0x0001003d2b73:
            if (puStack_48 != (undefined *)0x0) {
              puStack_40 = (undefined *)0x0;
              func_0x0001003afc60();
            }
            return lVar11;
          }
          bVar2 = *param_4;
          pbVar15 = param_4 + 1;
          uVar13 = (ushort)bVar2;
          if (0x7f < bVar2) {
            if ((bVar2 & 0xe0) != 0xc0) {
              if ((bVar2 & 0xf0) == 0xe0) {
                if (pbVar17 <= pbVar15) {
code_r0x0001003d2b23:
                  puVar12 = (undefined4 *)_errno();
                  *puVar12 = 0x16;
                  lVar11 = -1;
                  goto code_r0x0001003d2b73;
                }
                bVar3 = *pbVar15;
                if ((bVar3 & 0xc0) == 0x80) {
                  if (pbVar17 <= param_4 + 2) goto code_r0x0001003d2b23;
                  bVar1 = param_4[2];
                  pbVar15 = param_4 + 3;
                  if (((bVar1 & 0xc0) == 0x80) &&
                     (uVar13 = ((ushort)(bVar3 & 0x3f) | (ushort)bVar2 << 6) << 6 |
                               (ushort)(bVar1 & 0x3f), 0x7ff < uVar13)) goto code_r0x0001003d2abb;
                }
              }
code_r0x0001003d2a43:
              puVar12 = (undefined4 *)_errno();
              *puVar12 = 0x2a;
              lVar11 = -1;
              goto code_r0x0001003d2b73;
            }
            if (pbVar17 <= pbVar15) goto code_r0x0001003d2b23;
            bVar3 = *pbVar15;
            pbVar15 = param_4 + 2;
            if (((bVar3 & 0xc0) != 0x80) ||
               (uVar13 = (ushort)(bVar2 & 0x1f) << 6 | (ushort)(bVar3 & 0x3f),
               (ushort)(uVar13 - 1) < 0x7f)) goto code_r0x0001003d2a43;
          }
code_r0x0001003d2abb:
          puVar16 = puStack_40 + -1;
          if (puStack_40 == (undefined *)0x0) {
            puVar16 = (undefined *)0x0;
          }
          puVar19 = puVar16 + 3;
          if (puStack_38 < puVar19) {
            puStack_48 = (undefined *)qvector_reserve(&puStack_48,puStack_48,puVar19,1);
          }
          puStack_48[(longlong)(puVar16 + 2)] = 0;
          *(ushort *)(puStack_48 + (longlong)puVar16) = uVar13;
          param_4 = pbVar15;
          puStack_40 = puVar19;
        } while( true );
      }
      pbVar17 = param_4;
      puVar16 = param_5;
joined_r0x0001003d2bdf:
      while( true ) {
        while( true ) {
          if (param_4 + (longlong)param_5 <= pbVar17) {
            return (longlong)pbVar17 - (longlong)param_4;
          }
          bVar2 = *pbVar17;
          if ((char)bVar2 < '\0') break;
          if ((ulonglong)param_1[2] < param_1[1] + 1U) {
            lVar11 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,1);
            *param_1 = lVar11;
          }
          *(byte *)(param_1[1] + *param_1) = bVar2;
          param_1[1] = param_1[1] + 1;
          pbVar17 = pbVar17 + 1;
          puVar16 = puVar16 + -1;
        }
        if ((bVar2 & 0xe0) != 0xc0) break;
        if ((longlong)puVar16 < 2) goto code_r0x0001003d2ec6;
        bVar3 = pbVar17[1];
        if ((bVar2 == 0xc0) && (bVar3 == 0x80)) {
          lVar11 = *param_1;
          if ((ulonglong)param_1[2] < param_1[1] + 1U) {
            lVar11 = qvector_reserve(param_1,lVar11,param_1[1] + 1U,1);
            *param_1 = lVar11;
          }
          *(undefined1 *)(lVar11 + param_1[1]) = 0;
          param_1[1] = param_1[1] + 1;
          pbVar17 = pbVar17 + 2;
          puVar16 = puVar16 + -2;
        }
        else {
          if ((0x3f < (byte)(bVar3 + 0x80)) ||
             ((ushort)((ushort)(bVar2 & 0x1f) << 6 | (ushort)(bVar3 & 0x3f)) < 0x80))
          goto code_r0x0001003d2eb1;
          FUN_1000497a0(param_1,pbVar17,2);
          pbVar17 = pbVar17 + 2;
          puVar16 = puVar16 + -2;
        }
      }
      if ((bVar2 & 0xf0) == 0xe0) {
        if ((longlong)puVar16 < 3) {
code_r0x0001003d2ec6:
          puVar12 = (undefined4 *)_errno();
          *puVar12 = 0x16;
          return -1;
        }
        if ((((byte)(pbVar17[1] + 0x80) < 0x40) && ((byte)(pbVar17[2] + 0x80) < 0x40)) &&
           (uVar13 = ((ushort)(pbVar17[1] & 0x3f) | (ushort)bVar2 << 6) << 6 |
                     (ushort)(pbVar17[2] & 0x3f), 0x7ff < uVar13)) {
          if (0x3ff < (ushort)(uVar13 + 0x2800)) {
            FUN_1000497a0(param_1,pbVar17,3);
            pbVar17 = pbVar17 + 3;
            puVar16 = puVar16 + -3;
            goto joined_r0x0001003d2bdf;
          }
          if ((longlong)(puVar16 + -3) < 3) goto code_r0x0001003d2ec6;
          if ((((byte)(pbVar17[4] + 0x80) < 0x40) && ((byte)(pbVar17[5] + 0x80) < 0x40)) &&
             ((uVar13 = ((ushort)(pbVar17[4] & 0x3f) | (ushort)pbVar17[3] << 6) << 6 |
                        (ushort)(pbVar17[5] & 0x3f), 0x7ff < uVar13 &&
              ((0xdbff < uVar13 && (uVar13 < 0xe000)))))) {
            puStack_40 = (undefined *)0x0;
            puStack_38 = (undefined *)0x0;
            uStack_30 = 0;
            cVar6 = utf16_utf8(&puStack_40,auStackY_f423d + 0xf424d,2);
            if (cVar6 == '\0') {
              puVar12 = (undefined4 *)_errno();
              *puVar12 = 0x2a;
              if (puStack_40 != (undefined *)0x0) {
                puStack_38 = (undefined *)0x0;
                func_0x0001003afc60();
              }
              return -1;
            }
            puVar19 = puStack_38 + -1;
            if (puStack_38 == (undefined *)0x0) {
              puVar19 = (undefined *)0x0;
            }
            puVar14 = &UNK_10198c24b;
            if (puStack_38 != (undefined *)0x0) {
              puVar14 = puStack_40;
            }
            FUN_1000497a0(param_1,puVar14,puVar19);
            pbVar17 = pbVar17 + 6;
            puVar16 = puVar16 + -6;
            if (puStack_40 != (undefined *)0x0) {
              puStack_38 = (undefined *)0x0;
              func_0x0001003afc60();
            }
            goto joined_r0x0001003d2bdf;
          }
        }
      }
code_r0x0001003d2eb1:
      puVar12 = (undefined4 *)_errno();
      *puVar12 = 0x2a;
      return -1;
    }
    if ((((*param_2 == UNK_1019a4cf0) &&
         (iVar7 = func_0x0001015f0e32(param_2,&UNK_1019a4cf0), iVar7 == 0)) &&
        (param_3 != (char *)0x0)) &&
       ((*param_3 == 'M' && (iVar7 = func_0x0001015f0e32(param_3,&UNK_1019a4eb8), iVar7 == 0)))) {
      do {
        do {
          if (param_4 + (longlong)param_5 <= param_4) {
            return 0;
          }
          iVar7 = get_utf8_char(auStackY_f423d + 0xf424d);
          if (iVar7 == -1) {
            puVar12 = (undefined4 *)_errno();
            *puVar12 = 0x2a;
            return -1;
          }
        } while (iVar7 != 0);
        uVar4 = param_1[1];
        uVar18 = uVar4 + 2;
        if (uVar18 < uVar4) {
          uVar18 = 0x7fffffffffffffff;
        }
        if (uVar4 < uVar18) {
          if ((ulonglong)param_1[2] < uVar18) {
            lVar11 = qvector_reserve(param_1,*param_1,uVar18,1);
            *param_1 = lVar11;
          }
          func_0x0001015f0dcc(param_1[1] + *param_1,0,uVar18 - param_1[1]);
code_r0x0001003d2fc7:
          param_1[1] = uVar18;
        }
        else if ((uVar18 != uVar4) && (uVar18 < uVar4)) goto code_r0x0001003d2fc7;
        *(undefined2 *)(uVar4 + *param_1) = _UNK_1019c90a0;
      } while( true );
    }
  }
  puVar8 = (undefined8 *)FUN_1003b0be0(0x101f6e708,param_2,param_3);
  if (puVar8 == (undefined8 *)0xffffffffffffffff) {
    if ((_debug & 0x80000000) != 0) {
      FUN_10004bc80(&UNK_1019c7ec0,param_2,param_3);
    }
code_r0x0001003b2ece:
    lVar11 = -1;
  }
  else {
    puStack_48 = (undefined *)0x0;
    (*(code *)puVar8[2])(*puVar8,0,0,0);
    puStack_38 = param_5;
    lVar11 = 0x400;
    FUN_10002c830(param_1,0x400);
    uStack_30 = *param_1;
    puStack_48 = auStackY_f423d + 0xf424d;
    lVar20 = 0x400;
    lVar9 = (*(code *)puVar8[2])(*puVar8,auStackY_f423d + 0xf4215,&puStack_38,&uStack_30);
    while (lVar9 == -1) {
      piVar10 = (int *)_errno();
      if (*piVar10 != 7) {
        piVar10 = (int *)_errno();
        if (*piVar10 == 0x2a) {
          if ((_debug & 0x80000000) != 0) {
            FUN_10004bc80(&UNK_1019c7da0,param_2,param_3);
          }
        }
        else {
          piVar10 = (int *)_errno();
          if (*piVar10 == 0x16) {
            if ((_debug & 0x80000000) != 0) {
              FUN_10004bc80(&UNK_1019c7e00,param_2,param_3);
            }
          }
          else if ((_debug & 0x80000000) != 0) {
            puVar12 = (undefined4 *)_errno();
            FUN_10004bc80(&UNK_1019c7e90,param_2,param_3,*puVar12);
          }
        }
        if ((param_6 & 1) != 0) goto code_r0x0001003b2ece;
        goto code_r0x0001003b2e91;
      }
      lVar11 = lVar11 + 0x400;
      FUN_10002c830(param_1,lVar11);
      lVar20 = lVar20 + 0x400;
      uStack_30 = (*param_1 - lVar20) + lVar11;
      puStack_48 = auStackY_f423d + 0xf424d;
      lVar9 = (*(code *)puVar8[2])(*puVar8,auStackY_f423d + 0xf4215,&puStack_38,&uStack_30);
    }
    if (puStack_38 != (undefined *)0x0) {
      if (under_debugger == '\0') {
        interr(0x11);
        pcVar5 = (code *)swi(3);
        lVar11 = (*pcVar5)();
        return lVar11;
      }
      pcVar5 = (code *)swi(3);
      lVar11 = (*pcVar5)();
      return lVar11;
    }
code_r0x0001003b2e91:
    FUN_10002c830(param_1,lVar11 - lVar20);
    lVar11 = (longlong)param_5 - (longlong)puStack_38;
  }
  return lVar11;
}

