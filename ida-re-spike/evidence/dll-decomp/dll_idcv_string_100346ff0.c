// requested: idcv_string
// resolved: idcv_string @ 100346ff0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void idcv_string(char *param_1)

{
  longlong *plVar1;
  char cVar2;
  longlong lVar3;
  char *pcVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  undefined1 auStack_448 [32];
  longlong *plStack_428;
  char acStack_418 [1024];
  ulonglong uStack_18;
  
                    /* 0x346ff0  930  idcv_string */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_448;
  if (param_1 == (char *)0x0) {
code_r0x000100347022:
    func_0x0001003b4090(0x5fb);
  }
  else {
    do {
      cVar2 = *param_1;
      if (cVar2 == '\x02') {
        plVar1 = (longlong *)(param_1 + 8);
        acStack_418[0] = (char)*plVar1;
        uVar6 = (ulonglong)(acStack_418[0] != '\0');
        *plVar1 = 0;
        param_1[0x10] = '\0';
        param_1[0x11] = '\0';
        param_1[0x12] = '\0';
        param_1[0x13] = '\0';
        param_1[0x14] = '\0';
        param_1[0x15] = '\0';
        param_1[0x16] = '\0';
        param_1[0x17] = '\0';
        param_1[0x18] = '\0';
        param_1[0x19] = '\0';
        param_1[0x1a] = '\0';
        param_1[0x1b] = '\0';
        param_1[0x1c] = '\0';
        param_1[0x1d] = '\0';
        param_1[0x1e] = '\0';
        param_1[0x1f] = '\0';
        plStack_428 = plVar1;
        if (acStack_418[0] != '\0') {
          lVar3 = qvector_reserve(plVar1,0,uVar6 + 1,1);
          *plVar1 = lVar3;
          *(ulonglong *)(param_1 + 0x10) = uVar6 + 1;
          func_0x0001015f0dc6(lVar3,acStack_418,uVar6);
          *(undefined1 *)(uVar6 + *plVar1) = 0;
        }
code_r0x000100347171:
        *param_1 = '\a';
        goto code_r0x000100347176;
      }
      if (cVar2 == '\x03') {
        plVar1 = (longlong *)(param_1 + 8);
        realtoasc(acStack_418,0x400,plVar1,0x32);
        *plVar1 = 0;
        param_1[0x10] = '\0';
        param_1[0x11] = '\0';
        param_1[0x12] = '\0';
        param_1[0x13] = '\0';
        param_1[0x14] = '\0';
        param_1[0x15] = '\0';
        param_1[0x16] = '\0';
        param_1[0x17] = '\0';
        param_1[0x18] = '\0';
        param_1[0x19] = '\0';
        param_1[0x1a] = '\0';
        param_1[0x1b] = '\0';
        param_1[0x1c] = '\0';
        param_1[0x1d] = '\0';
        param_1[0x1e] = '\0';
        param_1[0x1f] = '\0';
        plStack_428 = plVar1;
        uVar5 = func_0x0001015f0e20(acStack_418);
        FUN_10002b4d0(plVar1,acStack_418,uVar5);
        goto code_r0x000100347171;
      }
      if (cVar2 == '\a') goto code_r0x000100347176;
      if (cVar2 == '\t') {
        plVar1 = (longlong *)(param_1 + 8);
        acStack_418[0] = (char)*plVar1;
        *plVar1 = 0;
        param_1[0x10] = '\0';
        param_1[0x11] = '\0';
        param_1[0x12] = '\0';
        param_1[0x13] = '\0';
        param_1[0x14] = '\0';
        param_1[0x15] = '\0';
        param_1[0x16] = '\0';
        param_1[0x17] = '\0';
        param_1[0x18] = '\0';
        param_1[0x19] = '\0';
        param_1[0x1a] = '\0';
        param_1[0x1b] = '\0';
        param_1[0x1c] = '\0';
        param_1[0x1d] = '\0';
        param_1[0x1e] = '\0';
        param_1[0x1f] = '\0';
        plStack_428 = plVar1;
        pcVar4 = (char *)qvector_reserve(plVar1,0,2,1);
        *plVar1 = (longlong)pcVar4;
        param_1[0x10] = '\x02';
        param_1[0x11] = '\0';
        param_1[0x12] = '\0';
        param_1[0x13] = '\0';
        param_1[0x14] = '\0';
        param_1[0x15] = '\0';
        param_1[0x16] = '\0';
        param_1[0x17] = '\0';
        *pcVar4 = acStack_418[0];
        *(undefined1 *)(*plVar1 + 1) = 0;
        goto code_r0x000100347171;
      }
      if (cVar2 != '\n') goto code_r0x000100347022;
      lVar3 = deref_idcv();
    } while (lVar3 != 0);
    get_qerrno();
  }
code_r0x000100347176:
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_448);
  return;
}

