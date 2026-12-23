// requested: del_aflags
// resolved: del_aflags @ 10007bdd0


/* WARNING: Removing unreachable block (ram,0x00010007e78d) */
/* WARNING: Removing unreachable block (ram,0x00010007e7b1) */
/* WARNING: Removing unreachable block (ram,0x00010007e7df) */
/* WARNING: Removing unreachable block (ram,0x00010007e7fa) */
/* WARNING: Removing unreachable block (ram,0x00010007e806) */
/* WARNING: Removing unreachable block (ram,0x00010007e80b) */
/* WARNING: Removing unreachable block (ram,0x00010007e80f) */

void del_aflags(ulonglong param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  char cVar3;
  longlong *plVar4;
  longlong lVar5;
  longlong *plVar6;
  ulonglong uStackX_8;
  undefined4 uStackX_10;
  
                    /* 0x7bdd0  276  del_aflags */
  uStackX_10 = 0;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  plVar2 = (longlong *)puVar1[0x9d];
  plVar4 = (longlong *)plVar2[1];
  cVar3 = *(char *)((longlong)plVar4 + 0x19);
  plVar6 = plVar2;
  while (cVar3 == '\0') {
    if ((ulonglong)plVar4[4] < param_1) {
      plVar4 = plVar4 + 2;
    }
    else {
      plVar6 = plVar4;
    }
    plVar4 = (longlong *)*plVar4;
    cVar3 = *(char *)((longlong)plVar4 + 0x19);
  }
  uStackX_8 = param_1;
  if (((*(char *)((longlong)plVar6 + 0x19) == '\0') && ((ulonglong)plVar6[4] <= param_1)) &&
     (plVar6 != plVar2)) {
    FUN_100061bb0(&uStackX_8,puVar1 + 0x9d,plVar6,0xd);
    FUN_100069500(*puVar1,param_1);
  }
  cVar3 = FUN_1000bfd10(puVar1,param_1);
  if (((cVar3 != '\0') || (lVar5 = rangeset_t_find_range(puVar1 + 0x66,param_1), lVar5 != 0)) &&
     (pcRam0000000101fddab8 != (code *)0x0)) {
    (*pcRam0000000101fddab8)(param_1,1);
  }
  return;
}

