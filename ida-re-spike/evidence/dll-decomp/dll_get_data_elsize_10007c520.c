// requested: get_data_elsize
// resolved: get_data_elsize @ 10007c520


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_data_elsize(longlong param_1,ulonglong param_2,short *param_3)

{
  undefined8 *puVar1;
  char cVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined1 auStack_188 [32];
  ulonglong uStack_168;
  undefined8 auStack_158 [2];
  undefined1 auStack_148 [272];
  ulonglong uStack_38;
  
                    /* 0x7c520  559  get_data_elsize */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_188;
  if (((uint)param_2 & 0x600) != 0x400) goto code_r0x00010006cf9b;
  uVar5 = param_2 & 0xf0000000;
  if (uVar5 < 0x70000001) {
    if ((uVar5 == 0x70000000) || (uVar5 < 0x40000001)) goto code_r0x00010006cf9b;
    if (uVar5 == 0x50000000) {
      if (param_3 == (short *)0x0) {
        uStack_168 = param_2;
        FUN_10006e200(puVar1,auStack_148,param_1);
      }
      goto code_r0x00010006cf9b;
    }
    if (uVar5 != 0x60000000) goto code_r0x00010006cf9b;
  }
  else if ((0xd0000000 < uVar5) || (uVar5 != 0xd0000000)) goto code_r0x00010006cf9b;
  if ((param_3 != (short *)0x0) ||
     (uStack_168 = param_2, param_3 = (short *)FUN_10006e200(puVar1,auStack_148,param_1),
     param_3 != (short *)0x0)) {
    if (uVar5 == 0x60000000) {
      auStack_158[0] = 0;
      cVar2 = func_0x000100200520(auStack_158,*(undefined8 *)param_3);
      if (cVar2 == '\0') {
        clear_tinfo_t(auStack_158);
      }
      else {
        func_0x0001000e1ea0(0,auStack_158[0],0);
        clear_tinfo_t(auStack_158);
      }
    }
    else {
      lVar3 = func_0x0001000a7060(puVar1,(int)*param_3);
      if (lVar3 == 0) {
        FUN_10006fb40(auStack_158,puVar1,param_1);
      }
      else if (*(longlong *)(lVar3 + 0x48) != 0) {
        lVar4 = FUN_10013ab00(puVar1 + 0xa7,param_1);
        if (lVar4 == 0) {
          lVar4 = FUN_1001da070(*puVar1,0x14);
        }
        else {
          lVar4 = *(longlong *)(lVar4 + 8);
        }
        (**(code **)(lVar3 + 0x48))(*(undefined8 *)(lVar3 + 8),param_1,lVar4 - param_1);
      }
    }
  }
code_r0x00010006cf9b:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_188);
  return;
}

