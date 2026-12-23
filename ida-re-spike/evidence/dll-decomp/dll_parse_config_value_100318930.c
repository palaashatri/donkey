// requested: parse_config_value
// resolved: parse_config_value @ 100318930


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 parse_config_value(undefined1 *param_1,undefined8 param_2,undefined8 *param_3)

{
  longlong lVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  longlong unaff_GS_OFFSET;
  longlong lStack_48;
  longlong lStack_40;
  longlong lStack_38;
  short sStack_30;
  longlong lStack_28;
  undefined1 uStack_20;
  longlong lStack_18;
  undefined4 uStack_10;
  undefined4 uStack_c;
  
                    /* 0x318930  1269  parse_config_value */
  lStack_48 = 0;
  lStack_40 = 0;
  lStack_38 = 0;
  lVar4 = param_3[1];
  if (lVar4 != 0) {
    lStack_48 = qalloc_or_throw(lVar4);
    lStack_38 = lVar4;
    func_0x0001015f0de4(lStack_48,*param_3,lVar4);
    lStack_40 = lVar4;
  }
  sStack_30 = *(short *)(param_3 + 3);
  lStack_28 = param_3[4];
  uStack_20 = *(undefined1 *)(param_3 + 5);
  uStack_10 = *(undefined4 *)(param_3 + 7);
  uStack_c = *(undefined4 *)((longlong)param_3 + 0x3c);
  lStack_18 = param_3[6];
  if (param_1 == (undefined1 *)0x0) goto code_r0x000100318bbe;
  free_idcv(param_1);
  lVar1 = lStack_18;
  lVar4 = lStack_28;
  switch(sStack_30) {
  case 2:
    lVar4 = func_0x000100357e20(param_2);
    if (*(ulonglong *)(lVar4 + 8) < 2) goto code_r0x000100318ba2;
  case 4:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 0x138) < iRam0000000101fde2b0) &&
       (FUN_1015f06f0(0x101fde2b0), iRam0000000101fde2b0 == -1)) {
      FUN_1015effcc(FUN_10197f9a0);
      FUN_1015f0684(0x101fde2b0);
    }
    FUN_100317df0(0x101fde298,param_2,&lStack_48);
    free_idcv(param_1);
    *param_1 = 7;
    *(undefined8 *)(param_1 + 8) = 0;
    *(undefined8 *)(param_1 + 0x10) = 0;
    *(undefined8 *)(param_1 + 0x18) = 0;
    lVar4 = lRam0000000101fde2a0;
    if (lRam0000000101fde2a0 == 0) {
code_r0x000100318b9e:
      uVar3 = 1;
    }
    else {
      uVar3 = qalloc_or_throw(lRam0000000101fde2a0);
      *(undefined8 *)(param_1 + 8) = uVar3;
      *(longlong *)(param_1 + 0x18) = lVar4;
      func_0x0001015f0de4(uVar3,uRam0000000101fde298,lVar4);
      *(longlong *)(param_1 + 0x10) = lVar4;
      uVar3 = 1;
    }
    break;
  case 3:
  case 5:
    free_idcv(param_1);
    *param_1 = 2;
    *(longlong *)(param_1 + 8) = lVar4;
    uVar3 = 1;
    break;
  default:
code_r0x000100318ba2:
    iVar2 = 0x552;
    goto code_r0x000100318ba7;
  case 8:
    free_idcv(param_1);
    *param_1 = 9;
    *(longlong *)(param_1 + 8) = lVar1;
    uVar3 = 1;
    break;
  case 0x2d:
    iVar2 = lex_get_token(param_2,&lStack_48,0);
    if (iVar2 == 0) {
      if (sStack_30 == 8) {
        lVar4 = -lStack_18;
        lStack_18 = lVar4;
        free_idcv(param_1);
        *param_1 = 9;
        *(longlong *)(param_1 + 8) = lVar4;
        uVar3 = 1;
        break;
      }
      if ((sStack_30 - 3U & 0xfffd) == 0) {
        lVar4 = -lStack_28;
        lStack_28 = lVar4;
        free_idcv(param_1);
        *param_1 = 2;
        *(longlong *)(param_1 + 8) = lVar4;
        uVar3 = 1;
        break;
      }
      iVar2 = 0x548;
    }
code_r0x000100318ba7:
    uVar3 = qstrerror(iVar2);
    FUN_100318430(param_2,&UNK_10198f5c4,uVar3);
code_r0x000100318bbe:
    uVar3 = 0;
    break;
  case 0x5b:
  case 0x7b:
    free_idcv(param_1);
    *param_1 = 8;
    *(undefined8 *)(param_1 + 8) = param_2;
    goto code_r0x000100318b9e;
  case 0x80:
  case 0x81:
  case 0x82:
  case 0x83:
  case 0x84:
  case 0x85:
    *param_1 = 4;
    if (((sStack_30 - 0x80U & 0xfffa) != 0) || (uVar3 = 1, sStack_30 == 0x81)) {
      uVar3 = 0;
    }
    *(undefined8 *)(param_1 + 8) = uVar3;
    uVar3 = 1;
  }
  if (lStack_48 != 0) {
    lStack_40 = 0;
    func_0x0001003afc60();
  }
  return uVar3;
}

