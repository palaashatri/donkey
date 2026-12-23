// requested: create_idcv_ref
// resolved: create_idcv_ref @ 100345ad0


undefined8 create_idcv_ref(char *param_1,char *param_2)

{
  char *pcVar1;
  char *pcVar2;
  code *pcVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  longlong lVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  
                    /* 0x345ad0  224  create_idcv_ref */
  uVar8 = uRam0000000101fe5a88;
  uVar9 = 0;
  qmutex_lock(uRam0000000101fe5a88);
  lVar7 = FUN_10034a670();
  pcVar1 = param_2 + -0x18;
  pcVar2 = *(char **)(lVar7 + 0x58);
  if ((pcVar2 <= pcVar1) && (pcVar1 < pcVar2 + *(longlong *)(lVar7 + 0x60) * 0x38)) {
    if (param_1 == (char *)0x0) {
      if (under_debugger == '\0') {
        interr(0xa60);
        pcVar3 = (code *)swi(3);
        uVar8 = (*pcVar3)();
        return uVar8;
      }
      pcVar3 = (code *)swi(3);
      uVar8 = (*pcVar3)();
      return uVar8;
    }
    if (*param_1 == '\x05') {
      FUN_1003409b0(*(undefined8 *)(param_1 + 8),param_1);
    }
    else if ((*param_1 == '\a') && (*(longlong *)(param_1 + 8) != 0)) {
      param_1[0x10] = '\0';
      param_1[0x11] = '\0';
      param_1[0x12] = '\0';
      param_1[0x13] = '\0';
      param_1[0x14] = '\0';
      param_1[0x15] = '\0';
      param_1[0x16] = '\0';
      param_1[0x17] = '\0';
      func_0x0001003afc60();
      param_1[0x18] = '\0';
      param_1[0x19] = '\0';
      param_1[0x1a] = '\0';
      param_1[0x1b] = '\0';
      param_1[0x1c] = '\0';
      param_1[0x1d] = '\0';
      param_1[0x1e] = '\0';
      param_1[0x1f] = '\0';
    }
    param_1[8] = '\0';
    param_1[9] = '\0';
    param_1[10] = '\0';
    param_1[0xb] = '\0';
    param_1[0xc] = '\0';
    param_1[0xd] = '\0';
    param_1[0xe] = '\0';
    param_1[0xf] = '\0';
    *param_1 = '\n';
    if (*param_2 == '\n') {
      uVar4 = *(undefined4 *)(param_2 + 0xc);
      uVar5 = *(undefined4 *)(param_2 + 0x10);
      uVar6 = *(undefined4 *)(param_2 + 0x14);
      *(undefined4 *)(param_1 + 8) = *(undefined4 *)(param_2 + 8);
      *(undefined4 *)(param_1 + 0xc) = uVar4;
      *(undefined4 *)(param_1 + 0x10) = uVar5;
      *(undefined4 *)(param_1 + 0x14) = uVar6;
    }
    else {
      *(uint *)(param_1 + 0x10) = ~(uint)(((longlong)pcVar1 - (longlong)pcVar2) / 0x38);
    }
    uVar9 = 1;
  }
  qmutex_unlock(uVar8);
  return uVar9;
}

