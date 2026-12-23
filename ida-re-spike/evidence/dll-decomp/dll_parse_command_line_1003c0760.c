// requested: parse_command_line
// resolved: parse_command_line @ 1003c0760


longlong parse_command_line(longlong *param_1,longlong param_2,longlong param_3,ulonglong param_4)

{
  longlong *plVar1;
  ulonglong uVar2;
  bool bVar3;
  int iVar4;
  uint uVar5;
  byte *pbVar6;
  longlong lVar7;
  ulonglong uVar8;
  byte *pbVar9;
  byte bVar10;
  char cVar11;
  uint uVar12;
  ulonglong uVar13;
  uint uStackX_20;
  longlong lStack_60;
  ulonglong uStack_58;
  ulonglong uStack_50;
  
                    /* 0x3c0760  1268  parse_command_line */
  if (param_3 == 0) {
    lVar7 = 0;
  }
  else {
    lStack_60 = 0;
    uStack_58 = 0;
    uStack_50 = 0;
    cVar11 = '\0';
    uVar13 = param_4 >> 2 & 0x3fffff01;
    uStackX_20 = (uint)uVar13;
    pbVar6 = (byte *)skip_spaces(param_3);
    bVar10 = *pbVar6;
    while (bVar10 != 0) {
      uVar12 = 0;
      pbVar6 = pbVar6 + 1;
      if (bVar10 == 0x22) {
        if (cVar11 == '\0') {
          cVar11 = '\"';
          goto code_r0x0001003c0acd;
        }
        if (cVar11 != '\"') goto code_r0x0001003c0957;
        cVar11 = '\0';
        if (((char)*pbVar6 < '\0') || (iVar4 = isspace(*pbVar6), iVar4 == 0)) {
          if (*pbVar6 == 0) goto code_r0x0001003c080e;
        }
        else {
code_r0x0001003c080e:
          if ((ulonglong)param_1[2] < param_1[1] + 1U) {
            lVar7 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18);
            *param_1 = lVar7;
          }
          plVar1 = (longlong *)(*param_1 + param_1[1] * 0x18);
          *plVar1 = 0;
          plVar1[1] = 0;
          plVar1[2] = 0;
          param_1[1] = param_1[1] + 1;
          lVar7 = *plVar1;
          uVar8 = plVar1[1];
          uVar2 = plVar1[2];
          *plVar1 = lStack_60;
          plVar1[1] = uStack_58;
          plVar1[2] = uStack_50;
          uVar13 = 0;
          uStackX_20 = 0;
          lStack_60 = lVar7;
          uStack_58 = uVar8;
          uStack_50 = uVar2;
        }
        pbVar6 = (byte *)skip_spaces(pbVar6);
      }
      else if (((cVar11 == '\0') && ((bVar10 & 0x80) == 0)) && (iVar4 = isspace(bVar10), iVar4 != 0)
              ) {
        if ((ulonglong)param_1[2] < param_1[1] + 1U) {
          lVar7 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18);
          *param_1 = lVar7;
        }
        plVar1 = (longlong *)(*param_1 + param_1[1] * 0x18);
        *plVar1 = 0;
        plVar1[1] = 0;
        plVar1[2] = 0;
        param_1[1] = param_1[1] + 1;
        lVar7 = *plVar1;
        uVar13 = plVar1[1];
        uVar8 = plVar1[2];
        *plVar1 = lStack_60;
        plVar1[1] = uStack_58;
        plVar1[2] = uStack_50;
        lStack_60 = lVar7;
        uStack_58 = uVar13;
        uStack_50 = uVar8;
        pbVar6 = (byte *)skip_spaces(pbVar6);
        uVar13 = 0;
        uStackX_20 = 0;
      }
      else {
code_r0x0001003c0957:
        bVar3 = true;
        uVar5 = uVar12;
        if ((char)uVar13 == '\0') {
          while (bVar10 == 0x5c) {
            bVar10 = *pbVar6;
            pbVar6 = pbVar6 + 1;
            uVar5 = uVar5 + 1;
          }
          if (bVar10 == 0x22) {
            if ((uVar5 & 1) == 0) {
              if ((cVar11 != '\0') && (*pbVar6 == 0x22)) {
                bVar10 = 0x22;
                pbVar6 = pbVar6 + 1;
              }
            }
            else {
              bVar3 = false;
              if (cVar11 == '\0') {
                uVar12 = 0x22;
              }
              cVar11 = (char)uVar12;
            }
            uVar5 = (int)uVar5 / 2;
          }
          if (uVar5 != 0) {
            do {
              uVar5 = uVar5 - 1;
              lVar7 = uStack_58 - 1;
              if (uStack_58 == 0) {
                lVar7 = 0;
              }
              uVar13 = lVar7 + 2;
              if (uStack_50 < uVar13) {
                lStack_60 = qvector_reserve(&lStack_60,lStack_60,uVar13,1);
              }
              *(undefined1 *)(lStack_60 + lVar7) = 0x5c;
              *(undefined1 *)(lStack_60 + 1 + lVar7) = 0;
              uStack_58 = uVar13;
            } while (uVar5 != 0);
            uVar13 = (ulonglong)uStackX_20;
          }
          if (bVar3) goto code_r0x0001003c0a22;
        }
        else {
code_r0x0001003c0a22:
          lVar7 = uStack_58 - 1;
          if (uStack_58 == 0) {
            lVar7 = 0;
          }
          uVar8 = lVar7 + 2;
          if (uStack_50 < uVar8) {
            lStack_60 = qvector_reserve(&lStack_60,lStack_60,uVar8,1);
          }
          *(byte *)(lStack_60 + lVar7) = bVar10;
          *(undefined1 *)(lStack_60 + 1 + lVar7) = 0;
          uStack_58 = uVar8;
        }
        if ((((bVar10 - 0x3c & 0xfd) == 0) && (cVar11 == '\0')) && ((char)uVar13 == '\0')) {
          uVar8 = uStack_58 - 1;
          if (uStack_58 == 0) {
            uVar8 = 0;
          }
          if ((uVar8 < 3) && (param_2 != 0)) {
            pbVar9 = (byte *)FUN_1003bfbd0(&lStack_60,param_3,pbVar6,param_2);
            if (pbVar9 != (byte *)0x0) {
              uStack_58 = 0;
              pbVar6 = pbVar9;
            }
          }
        }
      }
code_r0x0001003c0acd:
      bVar10 = *pbVar6;
    }
    if (1 < uStack_58) {
      if ((ulonglong)param_1[2] < param_1[1] + 1U) {
        lVar7 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,0x18);
        *param_1 = lVar7;
      }
      plVar1 = (longlong *)(*param_1 + param_1[1] * 0x18);
      *plVar1 = 0;
      plVar1[1] = 0;
      plVar1[2] = 0;
      param_1[1] = param_1[1] + 1;
      lVar7 = *plVar1;
      uVar13 = plVar1[2];
      *plVar1 = lStack_60;
      plVar1[1] = uStack_58;
      plVar1[2] = uStack_50;
      lStack_60 = lVar7;
      uStack_50 = uVar13;
    }
    lVar7 = param_1[1];
    if (lStack_60 != 0) {
      uStack_58 = 0;
      func_0x0001003afc60(lStack_60);
    }
  }
  return lVar7;
}

