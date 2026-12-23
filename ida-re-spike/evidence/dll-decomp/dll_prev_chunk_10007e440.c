// requested: prev_chunk
// resolved: prev_chunk @ 10007e440


/* WARNING: Possible PIC construction at 0x00010007e49a: Changing call to branch */
/* WARNING: Removing unreachable block (ram,0x00010007e49f) */
/* WARNING: Removing unreachable block (ram,0x00010007e4a5) */
/* WARNING: Removing unreachable block (ram,0x00010007e4be) */
/* WARNING: Removing unreachable block (ram,0x00010007e4c1) */
/* WARNING: Removing unreachable block (ram,0x00010007e4c5) */
/* WARNING: Removing unreachable block (ram,0x00010007e4ab) */

longlong prev_chunk(ulonglong param_1)

{
  ulonglong *puVar1;
  char cVar2;
  longlong *plVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  longlong lVar6;
  
                    /* 0x7e440  1301  prev_chunk */
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  cVar2 = func_0x0001000c07f0(lVar6);
  if (cVar2 == '\0') {
    FUN_1004298e0(*(undefined8 *)(lVar6 + 0x318));
    plVar3 = (longlong *)(lVar6 + 0x380);
  }
  else {
    FUN_1000c0820(lVar6,0);
    plVar3 = (longlong *)(lVar6 + 0x2b0);
  }
  puVar1 = (ulonglong *)plVar3[3];
  if (((puVar1 == (ulonglong *)0x0) || (param_1 < *puVar1)) || (puVar1[1] <= param_1)) {
    lVar6 = *plVar3;
    uVar4 = (plVar3[1] << 4) >> 4;
    if (0 < (longlong)uVar4) {
      do {
        uVar5 = uVar4 >> 1;
        if (*(ulonglong *)(lVar6 + 8 + uVar5 * 0x10) <= param_1) {
          lVar6 = lVar6 + uVar5 * 0x10 + 0x10;
          uVar5 = uVar4 + (-1 - uVar5);
        }
        uVar4 = uVar5;
      } while (0 < (longlong)uVar5);
      if (lVar6 != *plVar3) {
        plVar3[3] = lVar6 + -0x10;
        return *(longlong *)(lVar6 + -8) + -1;
      }
    }
  }
  else if (puVar1 != (ulonglong *)*plVar3) {
    plVar3[3] = (longlong)(puVar1 + -2);
    return puVar1[-1] - 1;
  }
  return -1;
}

