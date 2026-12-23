// requested: gen_rand_buf
// resolved: gen_rand_buf @ 1003af100


ulonglong gen_rand_buf(undefined8 param_1,undefined4 param_2)

{
  int iVar1;
  ulonglong uVar2;
  undefined8 auStackX_18 [2];
  
                    /* 0x3af100  518  gen_rand_buf */
  auStackX_18[0] = 0;
  uVar2 = CryptAcquireContextA(auStackX_18,0,0,1,0);
  if ((int)uVar2 == 0) {
    return uVar2 & 0xffffffffffffff00;
  }
  iVar1 = CryptGenRandom(auStackX_18[0],param_2,param_1);
  CryptReleaseContext(auStackX_18[0],0);
  return (ulonglong)(iVar1 != 0);
}

