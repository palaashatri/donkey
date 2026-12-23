// requested: 0x130003410
// resolved: FUN_130003410 @ 130003410


void FUN_130003410(longlong *param_1,void *param_2,size_t param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  
  uVar1 = param_3 + 1;
  if ((ulonglong)param_1[2] < uVar1) {
    lVar2 = qvector_reserve(param_1,*param_1,uVar1,1);
    *param_1 = lVar2;
  }
  param_1[1] = uVar1;
  memmove((void *)*param_1,param_2,param_3);
  *(undefined1 *)(param_3 + *param_1) = 0;
  return;
}

