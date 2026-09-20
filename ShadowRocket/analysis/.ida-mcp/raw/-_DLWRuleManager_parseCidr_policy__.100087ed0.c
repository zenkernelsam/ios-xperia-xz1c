// -[DLWRuleManager parseCidr:policy:] @ 0x100087ed0
void __cdecl -[DLWRuleManager parseCidr:policy:](DLWRuleManager *self, SEL a2, id a3, unsigned __int64 a4)
{
  unsigned int v6; // w23
  void *v7; // x20
  void *v8; // x22
  char v9; // w8
  void *v10; // x24
  unsigned __int8 v11; // w23
  void *v12; // x24
  void *v13; // x24
  int v14; // w25
  int v15; // [xsp+4h] [xbp-5Ch] BYREF
  _QWORD v16[2]; // [xsp+8h] [xbp-58h] BYREF

  v15 = 0;
  v6 = BYTE1(a4);
  v16[0] = 0;
  v16[1] = 0;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "componentsSeparatedByString:", CFSTR("/")));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectAtIndexedSubscript:", 0));
  v9 = 6;
  if ( (a4 & 0x10) == 0 )
    v9 = 4;
  if ( v6 >> v9 != 2 )
  {
    if ( -[DLWRuleManager maxCidrValue](self, "maxCidrValue") < WORD1(a4) )
      -[DLWRuleManager setMaxCidrValue:](self, "setMaxCidrValue:", WORD1(a4));
    if ( -[DLWRuleManager minCidrValue](self, "minCidrValue") > WORD1(a4) )
      -[DLWRuleManager setMinCidrValue:](self, "setMinCidrValue:", WORD1(a4));
  }
  if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"), &v15) )
  {
    if ( (unsigned __int64)objc_msgSend(v7, "count") < 2 )
    {
      v11 = 32;
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "lastObject"));
      v11 = (unsigned __int8)objc_msgSend(v10, "intValue");
      objc_release(v10);
      if ( v11 > 0x20u )
        goto LABEL_18;
    }
    goto LABEL_17;
  }
  if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"), v16) )
  {
    if ( (unsigned __int64)objc_msgSend(v7, "count") < 2 )
    {
      v11 = 0x80;
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "lastObject"));
      v11 = (unsigned __int8)objc_msgSend(v12, "intValue");
      objc_release(v12);
      if ( v11 > 0x80u )
        goto LABEL_18;
    }
    sub_10014DFA0(&self->ipv6set, v16, v11, a4);
    -[DLWRuleManager setIPCIDRCount:](
      self,
      "setIPCIDRCount:",
      (char *)-[DLWRuleManager IPCIDRCount](self, "IPCIDRCount") + 1);
    if ( (unsigned int)objc_msgSend(v8, "hasPrefix:", CFSTR("::ffff:")) )
    {
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "substringFromIndex:", 7));
      v14 = inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v13), "UTF8String"), &v15);
      objc_release(v13);
      if ( v14 )
      {
        if ( (v11 & 0xE0) != 0 )
          v11 = 32;
LABEL_17:
        sub_10014DFA0(&self->ipv4set, &v15, v11, a4);
        -[DLWRuleManager setIPCIDRCount:](
          self,
          "setIPCIDRCount:",
          (char *)-[DLWRuleManager IPCIDRCount](self, "IPCIDRCount") + 1);
      }
    }
  }
LABEL_18:
  objc_release(v8);
  objc_release(v7);
}
