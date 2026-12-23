// requested: reanalyze_noret_flag
// resolved: reanalyze_noret_flag @ 100224310


undefined8 reanalyze_noret_flag(undefined8 param_1)

{
  longlong lVar1;
  char cVar2;
  undefined8 *puVar3;
  
                    /* 0x224310  1504  reanalyze_noret_flag */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar3 = (undefined8 *)FUN_10013ab00(lVar1 + 0x588,param_1);
  if (puVar3 != (undefined8 *)0x0) {
    if ((*(uint *)(puVar3 + 2) >> 0xf & 1) == 0) goto code_r0x00010021faf8;
    puVar3 = (undefined8 *)FUN_10013ab00(lVar1 + 0x588,puVar3[3]);
  }
  if (puVar3 == (undefined8 *)0x0) {
    return 0;
  }
code_r0x00010021faf8:
  if (((*(uint *)(puVar3 + 2) >> 9 & 1) == 0) && (cVar2 = is_spec_ea(*puVar3), cVar2 == '\0')) {
    puVar3[2] = puVar3[2] & 0xfffffffffffffbff;
    puVar3[2] = puVar3[2] | 0x200;
    FUN_1002220a0(lVar1,puVar3,0);
    FUN_10021f970(lVar1,puVar3);
    return 1;
  }
  return 0;
}

