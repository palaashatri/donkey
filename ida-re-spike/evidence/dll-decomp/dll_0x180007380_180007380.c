// requested: 0x180007380
// resolved: FUN_180007380 @ 180007380


undefined8 FUN_180007380(longlong param_1,longlong param_2)

{
  undefined8 local_res10 [3];
  
  if (param_2 == 0x5f) {
    if (*(longlong *)(param_1 + 0x20) != -1) {
      netnode_check((longlong *)(param_1 + 0x20),"$ NE header",0,1);
    }
    if (*(longlong *)(param_1 + 0x28) != -1) {
      netnode_check(local_res10,"$ PE header",0,0);
      *(undefined8 *)(param_1 + 0x28) = local_res10[0];
    }
  }
  return 0;
}

