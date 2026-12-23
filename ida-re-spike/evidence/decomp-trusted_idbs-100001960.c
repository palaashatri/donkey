{
  "function": {
    "name": "FUN_100001960",
    "address": "100001960"
  },
  "code": "\r\nvoid FUN_100001960(void)\r\n\r\n{\r\n  DAT_101fde250 = CreateMutexA((LPSECURITY_ATTRIBUTES)0x0,0,\"$ IDA trusted_idbs\");\r\n  atexit(FUN_10197f930);\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}