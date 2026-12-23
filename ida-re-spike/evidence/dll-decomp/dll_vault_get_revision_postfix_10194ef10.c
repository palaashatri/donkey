// requested: vault_get_revision_postfix
// resolved: vault_get_revision_postfix @ 10194ef10


longlong * vault_get_revision_postfix(longlong *param_1,uint param_2,uint param_3,ulonglong param_4)

{
  int iVar1;
  longlong lVar2;
  undefined *puVar3;
  ulonglong uVar4;
  ulonglong uStackX_18;
  ulonglong uStackX_20;
  
                    /* 0x194ef10  1857  vault_get_revision_postfix */
  if (param_2 == param_3) {
    puVar3 = &UNK_1019bfae4;
  }
  else {
    param_4 = (ulonglong)param_3;
    puVar3 = &UNK_101e2a0e8;
  }
  uStackX_18 = (ulonglong)param_2;
  uStackX_20 = param_4;
  if (*param_1 != 0) {
    param_1[1] = 0;
    qfree();
    *param_1 = 0;
    param_1[2] = 0;
  }
  iVar1 = qvsnprintf(0,0,puVar3,&uStackX_18);
  if (iVar1 != 0) {
    uVar4 = (longlong)iVar1 + 1;
    if ((ulonglong)param_1[2] < uVar4) {
      lVar2 = qvector_reserve(param_1,*param_1,uVar4,1);
      *param_1 = lVar2;
    }
    param_1[1] = uVar4;
    qvsnprintf(*param_1,uVar4,puVar3,&uStackX_18);
  }
  return param_1;
}

