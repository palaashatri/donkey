{
  "function": {
    "name": "FUN_1015f5df0",
    "address": "1015f5df0"
  },
  "code": "\r\nundefined1 FUN_1015f5df0(void)\r\n\r\n{\r\n  undefined8 uVar1;\r\n  longlong lVar2;\r\n  longlong lVar3;\r\n  longlong lVar4;\r\n  undefined8 local_res18;\r\n  \r\n  lVar2 = DAT_101fddb40;\r\n  lVar4 = *(longlong *)(DAT_101fddb40 + 0x668) + 0x788;\r\n  FUN_100363aa0(lVar4,DAT_101fddb40,\"$ patches\",0);\r\n  for (lVar3 = FUN_100363890(lVar4,lVar2,0,0x50); lVar3 != -1;\r\n      lVar3 = FUN_100363990(lVar4,lVar2,lVar3,0x50)) {\r\n    uVar1 = FUN_100363820(lVar4,lVar2,lVar3,0x41);\r\n    local_res18 = CONCAT71(local_res18._1_7_,1);\r\n    FUN_1003639d0(lVar4,lVar2,lVar3,&local_res18,1,0x50);\r\n    local_res18 = uVar1;\r\n    FUN_1003639d0(lVar4,lVar2,lVar3,&local_res18,8,0x41);\r\n  }\r\n  return 1;\r\n}\r\n\r\n",
  "truncated": false
}