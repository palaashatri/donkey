// requested: zip_deflate_bytevec
// resolved: zip_deflate_bytevec @ 1003cb7d0


bool zip_deflate_bytevec(undefined8 param_1,undefined8 param_2)

{
  int iVar1;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x3cb7d0  1895  zip_deflate_bytevec */
  uStack_18 = 0;
  uStack_28 = param_1;
  uStack_20 = param_2;
  iVar1 = zip_deflate(&uStack_28,FUN_1003cacd0,FUN_1003cb020);
  return iVar1 == 0;
}

