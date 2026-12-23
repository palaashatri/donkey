// requested: qthread_equal
// resolved: qthread_equal @ 1003ba880


ulonglong qthread_equal(longlong param_1,longlong param_2)

{
  ulonglong in_RAX;
  
                    /* 0x3ba880  1446  qthread_equal */
  if ((param_1 == 0) || (param_2 == 0)) {
    return in_RAX & 0xffffffffffffff00;
  }
  return (ulonglong)
         CONCAT31((int3)((uint)*(int *)(param_2 + 8) >> 8),
                  *(int *)(param_1 + 8) == *(int *)(param_2 + 8));
}

