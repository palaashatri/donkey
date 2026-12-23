// requested: rebuild_nlist
// resolved: rebuild_nlist @ 100098350


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void rebuild_nlist(void)

{
  undefined8 *puVar1;
  char cVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  
                    /* 0x98350  1506  rebuild_nlist */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  FUN_100056c60(&UNK_101993fe8);
  uVar3 = FUN_1001da070(*puVar1,0x13);
  uVar4 = FUN_1001da070(*puVar1,0x14);
  if (uVar3 < uVar4) {
    do {
      show_auto(uVar3,0);
      cVar2 = FUN_1000956b0(puVar1,uVar3);
      if (cVar2 == '\0') {
        FUN_100090900(puVar1,uVar3);
      }
      else {
        FUN_100095820();
      }
      uVar3 = FUN_100073da0(puVar1,uVar3,0xffffffffffffffff,&UNK_10006b530,0);
      uVar4 = FUN_1001da070(*puVar1);
    } while (uVar3 < uVar4);
  }
                    /* WARNING: Could not recover jumptable at 0x000100098421. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*_callui)(0x18,10,0,&callui);
  return;
}

