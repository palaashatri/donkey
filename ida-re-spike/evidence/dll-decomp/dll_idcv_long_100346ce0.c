// requested: idcv_long
// resolved: idcv_long @ 100346ce0


undefined8 idcv_long(char *param_1)

{
  char cVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  undefined *puVar5;
  undefined8 uStackX_8;
  
                    /* 0x346ce0  927  idcv_long */
  if (param_1 == (char *)0x0) {
    uVar3 = func_0x0001003b4090(0x5fb);
    return uVar3;
  }
  while( true ) {
    cVar1 = *param_1;
    if (cVar1 == '\x02') {
      return 0;
    }
    if (cVar1 == '\x03') break;
    if (cVar1 == '\a') {
      puVar5 = &UNK_10198c24b;
      if (*(longlong *)(param_1 + 0x10) != 0) {
        puVar5 = *(undefined **)(param_1 + 8);
      }
      uStackX_8 = 0;
      qsscanf(puVar5,&UNK_10198f5e8,&uStackX_8);
      free_idcv(param_1);
      *(undefined8 *)(param_1 + 8) = uStackX_8;
      return 0;
    }
    if (cVar1 == '\t') goto code_r0x000100346ddd;
    if (cVar1 != '\n') {
      uVar3 = func_0x0001003b4090(0x5fb);
      return uVar3;
    }
    lVar4 = deref_idcv(param_1,2);
    if (lVar4 == 0) {
      uVar3 = get_qerrno();
      return uVar3;
    }
  }
  iVar2 = eetol(&uStackX_8,param_1 + 8,0);
  if (iVar2 != 1) {
    uVar3 = func_0x0001003413f0(iVar2);
    return uVar3;
  }
  *(undefined8 *)(param_1 + 8) = uStackX_8;
code_r0x000100346ddd:
  *param_1 = '\x02';
  return 0;
}

