// requested: create_dirtree
// resolved: create_dirtree @ 10033b850


/* WARNING: Removing unreachable block (ram,0x000100195079) */

undefined8 * create_dirtree(undefined8 param_1,longlong param_2)

{
  char *pcVar1;
  code *pcVar2;
  undefined8 uVar3;
  int iVar4;
  undefined8 *puVar5;
  undefined8 *puVar6;
  undefined1 auStackX_20 [8];
  
                    /* 0x33b850  217  create_dirtree */
  uVar3 = uRam0000000101fddb40;
  if (param_2 != 0) {
    iVar4 = -1;
    if ((1 < *(ulonglong *)(param_2 + 0x18)) &&
       (iVar4 = FUN_10010d4a0(uRam0000000101fddb40), iVar4 != -1)) {
      func_0x00010010ed70(iVar4,&UNK_100195190,param_1,1);
    }
    puVar5 = (undefined8 *)FUN_1015ef998(0xa8);
    if (puVar5 != (undefined8 *)0x0) {
      puVar5[1] = 0;
      puVar5[2] = 0;
      puVar5[3] = 0;
      *puVar5 = &UNK_10199f600;
      puVar5[4] = param_1;
      puVar5[5] = param_2;
      puVar5[6] = 0;
      puVar5[7] = 0;
      puVar5[8] = 0;
      puVar5[9] = 0;
      puVar5[10] = 0;
      puVar5[0xb] = 0;
      puVar5[0xe] = 0;
      puVar5[0xf] = 0;
      puVar5[0x10] = 0;
      FUN_100339c50(puVar5);
      *puVar5 = &UNK_10199f6a8;
      puVar5[0x12] = uVar3;
      puVar5[0x13] = 0xffffffffffffffff;
      *(int *)(puVar5 + 0x14) = iVar4;
      if (((*(longlong *)(puVar5[5] + 0x18) != 0) &&
          (pcVar1 = *(char **)(puVar5[5] + 0x10), pcVar1 != (char *)0x0)) && (*pcVar1 != '\0')) {
        puVar6 = (undefined8 *)FUN_1003637b0(auStackX_20,uVar3,pcVar1,0,0);
        puVar5[0x13] = *puVar6;
      }
    }
    return puVar5;
  }
  if (under_debugger == '\0') {
    interr(0xa59);
    pcVar2 = (code *)swi(3);
    puVar5 = (undefined8 *)(*pcVar2)();
    return puVar5;
  }
  pcVar2 = (code *)swi(3);
  puVar5 = (undefined8 *)(*pcVar2)();
  return puVar5;
}

