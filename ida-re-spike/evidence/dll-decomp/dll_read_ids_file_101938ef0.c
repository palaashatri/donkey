// requested: read_ids_file
// resolved: read_ids_file @ 101938ef0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void read_ids_file(longlong param_1,undefined8 param_2)

{
  uint uVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  uint uVar5;
  undefined1 auStack_68 [32];
  undefined8 auStack_48 [2];
  undefined1 *puStack_38;
  int iStack_30;
  undefined1 auStack_2c [20];
  byte abStack_18 [6];
  short sStack_12;
  ulonglong uStack_10;
  
                    /* 0x1938ef0  1495  read_ids_file */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  if ((param_1 == 0) || (*(longlong *)(param_1 + 8) == 0)) {
    FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_68);
    return;
  }
  *(undefined8 *)(param_1 + 0x38) = 0;
  *(undefined8 *)(param_1 + 0x40) = 0;
  if (*(undefined1 **)(param_1 + 0x18) != (undefined1 *)0x0) {
    **(undefined1 **)(param_1 + 0x18) = 0;
  }
  if (*(undefined1 **)(param_1 + 0x20) != (undefined1 *)0x0) {
    **(undefined1 **)(param_1 + 0x20) = 0;
  }
  auStack_48[0] = param_2;
  lVar3 = qfread(param_2,abStack_18,8);
  if (lVar3 != 8) goto code_r0x00010193909d;
  lVar3 = 0;
  do {
    lVar4 = lVar3 + 1;
    if (abStack_18[lVar3] != (&UNK_1019c7f90)[lVar3]) {
      uVar1 = -(uint)(abStack_18[lVar3] < (byte)(&UNK_1019c7f90)[lVar3]) | 1;
      goto code_r0x000101938f9d;
    }
    lVar3 = lVar4;
  } while (lVar4 != 6);
  uVar1 = 0;
code_r0x000101938f9d:
  if (uVar1 != 0) goto code_r0x00010193909d;
  uRam0000000101fe6590 = 0;
  if (sStack_12 != 8) {
    if (sStack_12 != 7) goto code_r0x00010193909d;
    uRam0000000101fe6590 = 1;
  }
  lVar3 = qfread(auStack_48[0],param_1 + 0x50,8);
  if (lVar3 != 8) goto code_r0x00010193909d;
  uVar1 = *(uint *)(param_1 + 0x54);
  if (((uVar1 == 0) || (uVar5 = *(uint *)(param_1 + 0x50), (ulonglong)uVar5 / 9 <= (ulonglong)uVar1)
      ) || (uVar5 < 0x11)) goto code_r0x00010193909d;
  uVar5 = uVar5 - 0x10;
  *(uint *)(param_1 + 0x50) = uVar5;
  if (uVar5 >> 3 <= uVar1) goto code_r0x00010193909d;
  if (*(uint *)(param_1 + 0x30) < uVar5) {
    if (*(uint *)(param_1 + 0x30) >> 3 < uVar1) {
      *(undefined4 *)(param_1 + 0x30) = 0;
    }
    else {
      *(uint *)(param_1 + 0x30) = uVar1 * 8;
      lVar3 = qalloc(uVar1 * 8);
      *(longlong *)(param_1 + 0x40) = lVar3;
      if (lVar3 == 0) goto code_r0x000101939094;
    }
code_r0x000101939070:
    if (*(int *)(param_1 + 0x30) != *(int *)(param_1 + 0x50)) {
      lVar3 = qtmpfile();
      *(longlong *)(param_1 + 0x38) = lVar3;
      if (lVar3 == 0) {
        if (*(int *)(param_1 + 0x30) != 0) {
          qfree(*(undefined8 *)(param_1 + 0x40));
        }
        goto code_r0x000101939094;
      }
    }
    iStack_30 = -1;
    *(undefined8 **)(param_1 + 0x48) = auStack_48;
    puStack_38 = auStack_2c;
    iVar2 = zip_inflate(param_1,&UNK_1019385c0,FUN_1019385d0);
    if ((iVar2 == 0) && (iStack_30 == 4)) {
      *(undefined8 *)(param_1 + 0x48) = 0;
    }
    else {
      if (*(longlong *)(param_1 + 0x38) != 0) {
        iVar2 = ferror();
        if (iVar2 == 0) {
          feof(*(undefined8 *)(param_1 + 0x38));
        }
        qfclose(*(undefined8 *)(param_1 + 0x38));
        *(undefined8 *)(param_1 + 0x38) = 0;
      }
      if (*(int *)(param_1 + 0x30) != 0) {
        qfree(*(undefined8 *)(param_1 + 0x40));
        *(undefined8 *)(param_1 + 0x40) = 0;
      }
    }
  }
  else {
    lVar3 = qalloc(uVar5);
    *(longlong *)(param_1 + 0x40) = lVar3;
    if (lVar3 != 0) {
      *(undefined4 *)(param_1 + 0x30) = *(undefined4 *)(param_1 + 0x50);
      goto code_r0x000101939070;
    }
code_r0x000101939094:
    *(undefined8 *)(param_1 + 0x40) = 0;
  }
code_r0x00010193909d:
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_68);
  return;
}

