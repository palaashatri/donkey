// requested: find_regvar
// resolved: find_regvar @ 100258330


ulonglong *
find_regvar(longlong param_1,ulonglong param_2,ulonglong param_3,longlong param_4,longlong param_5)

{
  int iVar1;
  ulonglong *puVar2;
  int iVar3;
  
                    /* 0x258330  464  find_regvar */
  if (((param_1 == 0) || ((*(uint *)(param_1 + 0x10) >> 0xf & 1) != 0)) ||
     ((param_2 != 0xffffffffffffffff && (param_3 <= param_2)))) {
    return (ulonglong *)0x0;
  }
  FUN_100257c00(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1);
  puVar2 = *(ulonglong **)(param_1 + 0x58);
  iVar3 = 0;
  if (0 < *(int *)(param_1 + 0x50)) {
    do {
      if (param_2 == 0xffffffffffffffff) {
code_r0x0001002583c1:
        if (param_4 == 0) {
          if (param_5 != 0) goto code_r0x0001002583eb;
          if (param_2 <= *puVar2) {
            return puVar2;
          }
        }
        else {
          iVar1 = _stricmp(puVar2[2],param_4);
          if (iVar1 == 0) {
            return puVar2;
          }
          if (param_5 != 0) {
code_r0x0001002583eb:
            iVar1 = _stricmp(puVar2[3],param_5);
            if (iVar1 == 0) {
              return puVar2;
            }
          }
        }
      }
      else {
        if (param_3 <= *puVar2) {
          return (ulonglong *)0x0;
        }
        if (param_2 < puVar2[1]) goto code_r0x0001002583c1;
      }
      iVar3 = iVar3 + 1;
      puVar2 = puVar2 + 5;
    } while (iVar3 < *(int *)(param_1 + 0x50));
  }
  return (ulonglong *)0x0;
}

