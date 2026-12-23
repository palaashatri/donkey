// requested: verify_tinfo
// resolved: verify_tinfo @ 1000e3530


/* WARNING: Removing unreachable block (ram,0x0001000e04e2) */

undefined4 verify_tinfo(ulonglong param_1)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined4 uVar3;
  ulonglong *puVar4;
  uint *puVar5;
  uint *puVar6;
  uint uVar7;
  ulonglong uVar8;
  
                    /* 0xe3530  1872  verify_tinfo */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x700);
  uVar7 = (uint)param_1;
  if (0xff < param_1) {
    puVar4 = (ulonglong *)FUN_1000d2390();
    if ((*(byte *)((longlong)puVar4 + 0x44) & 0x70) == 0x70) {
      if (*puVar4 < 0x100) goto DAT_1000e04e8;
      puVar4 = (ulonglong *)FUN_1000d2390(puVar2);
    }
    if (puVar4 != (ulonglong *)0x0) {
      puVar1 = puVar2 + 0x10;
      puVar6 = (uint *)*puVar1;
      for (puVar5 = puVar6; puVar5 != puVar6 + puVar2[0x11]; puVar5 = puVar5 + 1) {
        if (uVar7 == *puVar5) {
          return 0x4d0;
        }
      }
      uVar8 = puVar2[0x11] + 1;
      if ((ulonglong)puVar2[0x12] < uVar8) {
        puVar6 = (uint *)qvector_reserve(puVar1,puVar6,uVar8,4);
        *puVar1 = puVar6;
      }
      puVar6[puVar2[0x11]] = uVar7;
      puVar2[0x11] = puVar2[0x11] + 1;
      uVar3 = FUN_1000c7a20(*puVar2,puVar4,param_1,0);
      if (puVar2[0x11] == 0) {
        return uVar3;
      }
      puVar2[0x11] = puVar2[0x11] + -1;
      return uVar3;
    }
  }
DAT_1000e04e8:
  uVar7 = uVar7 & 0xf;
  if (((((uVar7 == 3) || (uVar7 == 4)) || (uVar7 == 5)) || (uVar7 == 6)) &&
     (((byte)param_1 & 0x30) == 0x30)) {
    uVar3 = 0x619;
  }
  else {
    uVar3 = 0;
  }
  return uVar3;
}

