// requested: btoa32
// resolved: btoa32 @ 1000aa630


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void btoa32(char *param_1,longlong param_2,uint param_3,undefined4 param_4)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  undefined8 uVar5;
  undefined1 auStack_a8 [32];
  int aiStack_88 [2];
  undefined1 auStack_80 [40];
  undefined1 auStack_58 [40];
  ulonglong uStack_30;
  
                    /* 0xaa630  110  btoa32 */
  uStack_30 = _DAT_101fb7140 ^ (ulonglong)auStack_a8;
  if (1 < param_2) {
    if (param_3 < 2) {
      param_1[1] = '\0';
      *param_1 = (char)param_3 + '0';
    }
    else {
      aiStack_88[0] = FUN_1003bd0c0(param_4);
      lVar1 = lRam0000000101fddb40;
      uVar5 = FUN_1000a9c10(lRam0000000101fddb40 + 0x410,param_3,aiStack_88,auStack_58);
      if ((aiStack_88[0] == 0x10) && ((*(uint *)(lVar1 + 0x410) & 0xe00) == 0xa00)) {
        qstpncpy(param_1,uVar5,param_2);
      }
      else {
        num2str_uint32(auStack_80,param_3,aiStack_88[0],0);
        iVar2 = qsnprintf(param_1,param_2,uVar5,auStack_80);
        if (((aiStack_88[0] == 0x10) &&
            (((uVar3 = *(uint *)(lVar1 + 0x410) & 0xe00, uVar3 == 0 || (uVar3 == 0x400)) &&
             (-1 < param_1[1])))) && (iVar4 = isdigit(param_1[1]), iVar4 != 0)) {
          func_0x0001015f0dc6(param_1,param_1 + 1,(longlong)iVar2 + 1);
        }
      }
    }
  }
  FUN_1015efaf0(uStack_30 ^ (ulonglong)auStack_a8);
  return;
}

