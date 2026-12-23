// requested: dirtree_findfirst
// resolved: dirtree_findfirst @ 10033baf0


undefined1 dirtree_findfirst(undefined8 param_1,longlong param_2,char *param_3)

{
  char *pcVar1;
  undefined1 uVar2;
  longlong lVar3;
  longlong lVar4;
  char *pcStackX_18;
  
                    /* 0x33baf0  343  dirtree_findfirst */
  pcStackX_18 = param_3;
  lVar3 = FUN_1003394f0(param_1,&pcStackX_18);
  pcVar1 = pcStackX_18;
  if (lVar3 == -1) {
    return 0;
  }
  if (pcStackX_18 != (char *)0x0) {
    lVar4 = func_0x0001015f0e20(pcStackX_18);
    if (lVar4 != 0) {
      FUN_10002b4d0(param_2,pcVar1,lVar4);
      goto code_r0x00010033bb63;
    }
  }
  *(undefined8 *)(param_2 + 8) = 0;
code_r0x00010033bb63:
  *(undefined8 *)(param_2 + 0x20) = 0;
  if ((lVar3 == 0) && (*pcVar1 == '\0')) {
    *(undefined8 *)(param_2 + 0x18) = 0xffffffffffffffff;
    uVar2 = 1;
  }
  else {
    *(longlong *)(param_2 + 0x18) = lVar3;
    uVar2 = FUN_1003369f0(param_1,param_2,0);
  }
  return uVar2;
}

