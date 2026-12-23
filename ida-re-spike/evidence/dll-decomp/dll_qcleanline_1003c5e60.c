// requested: qcleanline
// resolved: qcleanline @ 1003c5e60


longlong qcleanline(longlong *param_1,char param_2,uint param_3)

{
  char cVar1;
  int iVar2;
  ulonglong uVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  undefined *puVar7;
  
                    /* 0x3c5e60  1342  qcleanline */
  uVar6 = 0;
  if ((ulonglong)param_1[1] < 2) goto DAT_1003c605f;
  if (((param_3 & 2) != 0) || (param_2 != '\0')) {
    lVar4 = *param_1;
    while ((-1 < *(char *)(lVar4 + uVar6) && (iVar2 = isspace(*(char *)(lVar4 + uVar6)), iVar2 != 0)
           )) {
      uVar6 = uVar6 + 1;
    }
    lVar4 = param_1[1];
    if (param_2 != '\0') {
      uVar3 = lVar4 - 1U;
      if (lVar4 == 0) {
        uVar3 = 0;
      }
      if (uVar6 < uVar3) {
        if (((undefined *)*param_1)[uVar6] == param_2) {
          lVar4 = 0;
        }
        else {
          if ((param_3 & 4) == 0) goto code_r0x0001003c5f52;
          uVar3 = 0;
          if (lVar4 != 0) {
            uVar3 = lVar4 - 1U;
          }
          if (uVar3 < uVar6) {
code_r0x0001003c5f34:
            lVar4 = -1;
          }
          else {
            puVar7 = &UNK_10198c24b;
            if (lVar4 != 0) {
              puVar7 = (undefined *)*param_1;
            }
            lVar4 = func_0x0001015f0dd2(puVar7 + uVar6,(int)param_2);
            if (lVar4 == 0) goto code_r0x0001003c5f34;
            lVar4 = lVar4 - (longlong)puVar7;
          }
          if (lVar4 == -1) goto code_r0x0001003c5f52;
        }
        FUN_10002c780(param_1,lVar4);
      }
    }
  }
code_r0x0001003c5f52:
  if (1 < (ulonglong)param_1[1]) {
    if ((param_3 & 1) != 0) {
      while( true ) {
        lVar4 = param_1[1] + -1;
        if (param_1[1] == 0) {
          lVar4 = 0;
        }
        if (lVar4 == 0) {
          cVar1 = '\0';
        }
        else {
          cVar1 = *(char *)(lVar4 + -1 + *param_1);
        }
        if ((cVar1 < '\0') || (iVar2 = isspace(cVar1), iVar2 == 0)) break;
        uVar3 = param_1[1] - 1;
        if ((longlong)uVar3 < 2) {
          if (*param_1 != 0) {
            param_1[1] = 0;
            func_0x0001003afc60();
            *param_1 = 0;
            param_1[2] = 0;
          }
        }
        else {
          if ((ulonglong)param_1[2] < uVar3) {
            lVar4 = qvector_reserve(param_1,*param_1,uVar3,1);
            *param_1 = lVar4;
          }
          param_1[1] = uVar3;
          *(undefined1 *)(*param_1 + -1 + uVar3) = 0;
        }
      }
    }
    if (((1 < (ulonglong)param_1[1]) && ((param_3 & 2) != 0)) && (uVar6 != 0)) {
      lVar4 = 0;
      uVar3 = param_1[1] - 1;
      if (uVar3 != 0) {
        if (uVar6 < uVar3) {
          lVar4 = uVar3 - uVar6;
          func_0x0001015f0dc6(*param_1,*param_1 + uVar6,lVar4);
        }
        uVar6 = lVar4 + 1;
        if ((ulonglong)param_1[2] < uVar6) {
          lVar5 = qvector_reserve(param_1,*param_1,uVar6,1);
          *param_1 = lVar5;
        }
        param_1[1] = uVar6;
        *(undefined1 *)(lVar4 + *param_1) = 0;
      }
    }
  }
DAT_1003c605f:
  lVar4 = param_1[1] + -1;
  if (param_1[1] == 0) {
    lVar4 = 0;
  }
  return lVar4;
}

