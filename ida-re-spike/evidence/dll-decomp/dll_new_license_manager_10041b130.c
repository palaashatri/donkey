// requested: new_license_manager
// resolved: new_license_manager @ 10041b130


undefined8 * new_license_manager(void)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  
                    /* 0x41b130  1225  new_license_manager */
  puVar1 = (undefined8 *)FUN_1015ef998(0x228);
  if (puVar1 == (undefined8 *)0x0) {
    return (undefined8 *)0x0;
  }
  FUN_1004145c0(puVar1);
  *puVar1 = &UNK_1019cc700;
  puVar1[0x31] = 0;
  puVar1[0x32] = 0;
  puVar1[0x33] = 0;
  puVar1[0x34] = 0;
  puVar1[0x35] = 0;
  uVar2 = qmutex_create();
  puVar1[0x36] = uVar2;
  puVar1[0x37] = 0;
  puVar1[0x38] = 0;
  puVar1[0x39] = 0;
  puVar1[0x3a] = 0;
  puVar1[0x3b] = 0;
  puVar1[0x3c] = 0;
  puVar1[0x3d] = 0;
  puVar1[0x3e] = 0;
  *(undefined4 *)(puVar1 + 0x3f) = 10;
  *(undefined4 *)((longlong)puVar1 + 0x1fc) = 0x1c20;
  *(undefined1 *)(puVar1 + 0x40) = 0;
  puVar1[0x41] = 0;
  puVar1[0x42] = 0;
  puVar1[0x43] = 0;
  *(undefined1 *)(puVar1 + 0x44) = 0;
  return puVar1;
}

