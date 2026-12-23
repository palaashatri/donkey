// requested: btoa128
// resolved: btoa128 @ 1000aa4c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void btoa128(longlong param_1,longlong param_2,undefined8 *param_3,undefined4 param_4)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  undefined8 uVar5;
  undefined1 auStack_148 [32];
  int iStack_128;
  undefined1 uStack_120;
  int aiStack_118 [4];
  undefined4 uStack_108;
  undefined4 uStack_104;
  undefined4 uStack_100;
  undefined4 uStack_fc;
  undefined1 auStack_f8 [48];
  undefined1 auStack_c8 [144];
  ulonglong uStack_38;
  
                    /* 0xaa4c0  109  btoa128 */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_148;
  if (1 < param_2) {
    aiStack_118[0] = FUN_1003bd0c0(param_4);
    lVar1 = lRam0000000101fddb40;
    if ((param_3[1] == 0) ||
       ((aiStack_118[0] == 0x10 && ((*(uint *)(lRam0000000101fddb40 + 0x410) & 0xe00) == 0xa00)))) {
      uStack_120 = 0;
      iStack_128 = aiStack_118[0];
      FUN_1000a9ff0(param_1,param_2,*param_3,0);
    }
    else {
      uVar5 = FUN_1000a9c10(lRam0000000101fddb40 + 0x410,0x22b,aiStack_118,auStack_f8);
      uStack_108 = *(undefined4 *)param_3;
      uStack_104 = *(undefined4 *)((longlong)param_3 + 4);
      uStack_100 = *(undefined4 *)(param_3 + 1);
      uStack_fc = *(undefined4 *)((longlong)param_3 + 0xc);
      num2str_uint128(auStack_c8,&uStack_108,aiStack_118[0],0);
      iVar2 = qsnprintf(param_1,param_2,uVar5,auStack_c8);
      if (((aiStack_118[0] == 0x10) &&
          (((uVar3 = *(uint *)(lVar1 + 0x410) & 0xe00, uVar3 == 0 || (uVar3 == 0x400)) &&
           (-1 < *(char *)(param_1 + 1))))) && (iVar4 = isdigit(*(char *)(param_1 + 1)), iVar4 != 0)
         ) {
        func_0x0001015f0dc6(param_1,param_1 + 1,(longlong)iVar2 + 1);
      }
    }
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_148);
  return;
}

