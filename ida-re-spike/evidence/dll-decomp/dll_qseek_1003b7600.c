// requested: qseek
// resolved: qseek @ 1003b7600


longlong qseek(void)

{
  longlong lVar1;
  
                    /* 0x3b7600  1417  qseek */
  lVar1 = _lseeki64();
  if (lVar1 == -1) {
    func_0x0001003b4090(1);
  }
  return lVar1;
}

