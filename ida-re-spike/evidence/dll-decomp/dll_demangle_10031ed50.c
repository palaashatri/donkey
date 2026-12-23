// requested: demangle
// resolved: demangle @ 10031ed50


undefined8 demangle(void)

{
  undefined8 uVar1;
  
                    /* 0x31ed50  321  demangle */
  if (cRam0000000101fe59e0 == '\0') {
    cRam0000000101fe59e0 = 1;
    uVar1 = FUN_10031df80();
    cRam0000000101fe59e0 = 0;
    return uVar1;
  }
  return 0xfffffffe;
}

