// requested: del_mapping
// resolved: del_mapping @ 1001858c0


/* WARNING: Removing unreachable block (ram,0x0001000edc64) */
/* WARNING: Removing unreachable block (ram,0x0001000edc82) */
/* WARNING: Removing unreachable block (ram,0x0001000edc90) */
/* WARNING: Removing unreachable block (ram,0x0001000edca0) */
/* WARNING: Removing unreachable block (ram,0x0001000edbf5) */
/* WARNING: Removing unreachable block (ram,0x0001000edc0d) */
/* WARNING: Removing unreachable block (ram,0x0001000edbd1) */
/* WARNING: Removing unreachable block (ram,0x0001000edc12) */
/* WARNING: Removing unreachable block (ram,0x0001000edc46) */
/* WARNING: Removing unreachable block (ram,0x0001000edc54) */
/* WARNING: Removing unreachable block (ram,0x0001000edc62) */
/* WARNING: Removing unreachable block (ram,0x0001000edca8) */

void del_mapping(undefined8 param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  longlong *plVar3;
  undefined8 *puVar4;
  int iVar5;
  uint uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  undefined8 unaff_RDI;
  
                    /* 0x1858c0  292  del_mapping */
  puVar4 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  FUN_10013a720(puVar4 + 0xfc,param_1,1);
  uVar8 = FUN_1001da070(*puVar4,0x14);
  uVar9 = FUN_1001da070(*puVar4,0x13);
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar7 = func_0x000100131b40();
  if ((((uVar7 & 2) == 0) && (uVar9 != 0xffffffffffffffff)) &&
     (lVar1 = plVar3[3], uVar9 <= *(ulonglong *)(lVar1 + 0x10))) {
    uVar7 = 0x100000000;
    if (*(int *)(lVar1 + 0x18) == 8) {
      uVar7 = 0xffffffffffffffff;
    }
    if (uVar7 < uVar8) {
      uVar8 = uVar7;
    }
    uVar2 = *(undefined8 *)(*plVar3 + 0x5e0);
    iVar5 = FUN_1000eebf0(0x28);
    uVar6 = getinf(10);
    if ((*(uint *)(&UNK_101997370 + (longlong)iVar5 * 4) & uVar6) != 0) {
      uVar7 = uVar9;
      if (uVar8 < uVar9) {
        uVar7 = uVar8;
        uVar8 = uVar9;
      }
      uVar9 = 0xfffffffffffffffe;
      if (uVar8 != 0xffffffffffffffff) {
        uVar9 = uVar8;
      }
      if (uVar7 != uVar9) {
        FUN_1000ef140(uVar2,iVar5,uVar7,uVar9,unaff_RDI);
      }
    }
  }
  return;
}

