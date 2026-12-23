// requested: throw_idc_exception
// resolved: throw_idc_exception @ 10004c290


undefined4 throw_idc_exception(undefined8 param_1,longlong param_2)

{
  undefined4 uVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined1 auStack_28 [8];
  undefined8 uStack_20;
  undefined8 uStack_18;
  undefined8 uStack_10;
  
                    /* 0x4c290  1772  throw_idc_exception */
  uVar2 = find_idc_class(&UNK_10198f558);
  idcv_object(param_1,uVar2);
  auStack_28[0] = 2;
  uStack_18 = 0;
  uStack_10 = 0;
  uStack_20 = 0;
  free_idcv(auStack_28);
  if (param_2 == 0) {
    lVar3 = 0;
  }
  else {
    lVar3 = func_0x0001015f0e20(param_2);
  }
  auStack_28[0] = 7;
  uStack_20 = 0;
  uStack_18 = 0;
  uStack_10 = 0;
  if (lVar3 != 0) {
    FUN_10002b4d0(&uStack_20,param_2,lVar3);
  }
  set_idcv_attr(param_1,&UNK_10198f568,auStack_28,0);
  uVar1 = set_qerrno(0x5a);
  free_idcv(auStack_28);
  return uVar1;
}

