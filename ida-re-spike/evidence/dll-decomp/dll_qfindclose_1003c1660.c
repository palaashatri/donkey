// requested: qfindclose
// resolved: qfindclose @ 1003c1660


void qfindclose(longlong param_1)

{
                    /* 0x3c1660  1360  qfindclose */
  if (*(longlong *)(param_1 + 0x248) != -1) {
    _findclose();
    *(undefined8 *)(param_1 + 0x248) = 0xffffffffffffffff;
  }
  return;
}

