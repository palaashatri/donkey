// requested: qgetline
// resolved: qgetline @ 1003bba90


longlong qgetline(longlong *param_1,longlong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  code *pcVar3;
  int iVar4;
  longlong lVar5;
  char *pcVar6;
  undefined4 *puVar7;
  longlong lVar8;
  longlong lVar9;
  
                    /* 0x3bba90  1378  qgetline */
  param_1[1] = 0;
  lVar8 = 0;
  iVar4 = feof(param_2);
  if (iVar4 == 0) {
    do {
      uVar1 = param_1[1];
      lVar9 = uVar1 + 0x3ff;
      if (uVar1 == 0) {
        lVar9 = 0x400;
      }
      if (lVar9 == 0) {
        if (*param_1 != 0) {
          param_1[1] = 0;
          qfree();
          *param_1 = 0;
          param_1[2] = 0;
        }
      }
      else {
        uVar2 = lVar9 + 1;
        if (uVar1 < uVar2) {
          if ((ulonglong)param_1[2] < uVar2) {
            lVar5 = qvector_reserve(param_1,*param_1,uVar2,1);
            *param_1 = lVar5;
          }
          func_0x0001015f0dcc(param_1[1] + *param_1,0,uVar2 - param_1[1]);
code_r0x0001003bbb51:
          param_1[1] = uVar2;
        }
        else if ((uVar2 != uVar1) && (uVar2 < uVar1)) goto code_r0x0001003bbb51;
        *(undefined1 *)(lVar9 + *param_1) = 0;
      }
      if (param_1[1] - lVar8 < 0) {
        if (under_debugger == '\0') {
          interr(0x4c9);
          pcVar3 = (code *)swi(3);
          lVar8 = (*pcVar3)();
          return lVar8;
        }
        pcVar3 = (code *)swi(3);
        lVar8 = (*pcVar3)(lVar8 + *param_1);
        return lVar8;
      }
      if (param_2 == 0) {
        func_0x0001003b4090(1);
        puVar7 = (undefined4 *)_errno();
        *puVar7 = 9;
        func_0x0001003b4090(1);
code_r0x0001003bbc12:
        if (lVar8 == 0) goto code_r0x0001003bbc76;
        goto code_r0x0001003bbc17;
      }
      lVar9 = fgets(lVar8 + *param_1,param_1[1] - lVar8,param_2);
      if (lVar9 == 0) goto code_r0x0001003bbc12;
      lVar9 = *param_1;
      lVar5 = func_0x0001015f0e20(lVar9 + lVar8);
      lVar8 = lVar8 + lVar5;
      if (lVar8 != 0) {
        lVar5 = lVar8 + -1;
        if ((param_1[1] != 0) || (pcVar6 = (char *)0x101fdda60, lVar5 != 0)) {
          pcVar6 = (char *)(lVar9 + lVar5);
        }
        if (*pcVar6 == '\n') {
          lVar8 = lVar5;
          break;
        }
      }
      iVar4 = feof(param_2);
    } while (iVar4 == 0);
    if (lVar8 == 0) {
      if (*param_1 != 0) {
        param_1[1] = 0;
        qfree();
        *param_1 = 0;
        param_1[2] = 0;
        return 0;
      }
    }
    else {
code_r0x0001003bbc17:
      uVar1 = lVar8 + 1;
      uVar2 = param_1[1];
      if (uVar2 < uVar1) {
        if ((ulonglong)param_1[2] < uVar1) {
          lVar9 = qvector_reserve(param_1,*param_1,uVar1,1);
          *param_1 = lVar9;
        }
        func_0x0001015f0dcc(param_1[1] + *param_1,0,uVar1 - param_1[1]);
        param_1[1] = uVar1;
        *(undefined1 *)(lVar8 + *param_1) = 0;
        return lVar8;
      }
      if ((uVar1 != uVar2) && (uVar1 < uVar2)) {
        param_1[1] = uVar1;
      }
      *(undefined1 *)(lVar8 + *param_1) = 0;
    }
  }
  else {
code_r0x0001003bbc76:
    lVar8 = -1;
  }
  return lVar8;
}

