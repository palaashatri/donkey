// requested: qlgetz
// resolved: qlgetz @ 1003bf450


char * qlgetz(int *param_1,longlong param_2,char *param_3,ulonglong param_4)

{
  int *piVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uVar4;
  char *pcVar5;
  undefined8 uVar6;
  char acStackX_18 [16];
  
                    /* 0x3bf450  1387  qlgetz */
  if (0 < (longlong)param_4) {
    uVar4 = 0;
    uVar6 = 0;
    if (param_2 != -1) {
      if (param_1 == (int *)0x0) {
        uVar6 = 0xffffffffffffffff;
      }
      else {
        piVar1 = param_1 + 2;
        if (*param_1 < 2) {
          iVar2 = qfseek(*(undefined8 *)piVar1,0,1);
          if (iVar2 == 0) {
            uVar6 = qftell(*(undefined8 *)piVar1);
          }
          else {
            uVar6 = 0xffffffffffffffff;
          }
        }
        else {
          uVar6 = *(undefined8 *)(param_1 + 6);
        }
        if (*param_1 < 2) {
          iVar2 = qfseek(*(undefined8 *)piVar1,param_2,0);
          if (iVar2 == 0) {
            qftell(*(undefined8 *)piVar1);
          }
        }
        else {
          *(longlong *)(param_1 + 6) = param_2;
        }
      }
    }
    pcVar5 = param_3;
    do {
      uVar4 = uVar4 + 1;
      if ((param_4 <= uVar4) || (param_1 == (int *)0x0)) {
code_r0x0001003bf53d:
        *pcVar5 = '\0';
        break;
      }
      if (*param_1 < 2) {
        lVar3 = qfread(*(undefined8 *)(param_1 + 2),acStackX_18,1);
      }
      else {
        lVar3 = FUN_1003bed90(param_1);
      }
      if (lVar3 != 1) goto code_r0x0001003bf53d;
      *pcVar5 = acStackX_18[0];
      pcVar5 = pcVar5 + 1;
    } while (acStackX_18[0] != '\0');
    if ((param_2 != -1) && (param_1 != (int *)0x0)) {
      if (*param_1 < 2) {
        iVar2 = qfseek(*(undefined8 *)(param_1 + 2),uVar6,0);
        if (iVar2 == 0) {
          qftell(*(undefined8 *)(param_1 + 2));
        }
      }
      else {
        *(undefined8 *)(param_1 + 6) = uVar6;
      }
    }
  }
  return param_3;
}

