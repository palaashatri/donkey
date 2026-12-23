// requested: rename_regvar
// resolved: rename_regvar @ 100258470


undefined8 rename_regvar(longlong param_1,ulonglong *param_2,longlong param_3)

{
  undefined8 uVar1;
  ulonglong uVar2;
  char cVar3;
  int iVar4;
  int iVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  
                    /* 0x258470  1566  rename_regvar */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if ((((param_1 == 0) || ((*(uint *)(param_1 + 0x10) >> 0xf & 1) != 0)) ||
      (param_2 == (ulonglong *)0x0)) || (param_3 == 0)) {
    return 0xffffffff;
  }
  iVar4 = func_0x0001015f0e32(param_3,param_2[3]);
  if (iVar4 != 0) {
    iVar4 = func_0x0001015f0e32(param_3,param_2[2]);
    if (iVar4 != 0) {
      uVar6 = *param_2;
      uVar2 = param_2[1];
      if ((uVar6 == 0xffffffffffffffff) || (uVar6 < uVar2)) {
        FUN_100257c00(uVar1,param_1);
        puVar7 = *(ulonglong **)(param_1 + 0x58);
        iVar4 = 0;
        if (0 < *(int *)(param_1 + 0x50)) {
          do {
            if (uVar6 == 0xffffffffffffffff) {
code_r0x000100258531:
              iVar5 = _stricmp(puVar7[3],param_3);
              if (iVar5 == 0) {
                iVar4 = func_0x0001015f0e32(puVar7[3],param_3);
                if (iVar4 == 0) {
                  return 0xfffffffd;
                }
                break;
              }
            }
            else {
              if (uVar2 <= *puVar7) break;
              if (uVar6 < puVar7[1]) goto code_r0x000100258531;
            }
            iVar4 = iVar4 + 1;
            puVar7 = puVar7 + 5;
          } while (iVar4 < *(int *)(param_1 + 0x50));
        }
      }
      cVar3 = is_uname(param_3);
      if ((cVar3 == '\0') ||
         (cVar3 = FUN_100090e20(uVar1,param_1,param_3,1,*param_2,param_2[1]), cVar3 != '\0')) {
        return 0xfffffffd;
      }
    }
    qfree(param_2[3]);
    uVar6 = qstrdup(param_3);
    param_2[3] = uVar6;
    FUN_100258070(uVar1,param_1,1);
  }
  return 0;
}

