// -[DLWRuleManager proxyNameWithResult:host:group:] @ 0x100092a7c
id __cdecl -[DLWRuleManager proxyNameWithResult:host:group:](DLWRuleManager *self, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  NSString *v9; // x23
  unsigned int v10; // w0
  NSString *v11; // x22
  unsigned int v12; // w22
  __int64 v13; // x2
  id v14; // x20
  unsigned __int8 v16; // w23
  void *v17; // x24
  const char *v18; // x25
  unsigned int v19; // w8
  NSString *v20; // x23
  int v21; // [xsp+2Ch] [xbp-44h] BYREF

  v8 = objc_retain(a3);
  v9 = (NSString *)objc_retain(a4);
  v10 = (unsigned int)objc_msgSend(v8, "ruleType");
  if ( v10 - 1 < 3 )
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "query"));
    objc_release(v9);
LABEL_3:
    v9 = v11;
    goto LABEL_4;
  }
  if ( v10 == 6 )
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "query"));
    objc_release(v9);
    v16 = (unsigned __int8)objc_msgSend(v8, "cidr");
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "query"));
    v18 = (const char *)objc_msgSend(objc_retainAutorelease(v17), "UTF8String");
    objc_release(v17);
    if ( inet_pton(2, v18, &v21) )
    {
      v19 = v21 & bswap32(~(0xFFFFFFFF >> v16));
      v20 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%u.%u.%u.%u"),
                (unsigned __int8)v19,
                BYTE1(v19),
                BYTE2(v19),
                HIBYTE(v19)));
      objc_release(v11);
      v11 = v20;
    }
    goto LABEL_3;
  }
LABEL_4:
  v12 = (unsigned int)objc_msgSend(v8, "serverIndex");
  if ( (unsigned int)objc_msgSend(v8, "ruleType") == 13 )
    v13 = 0xFFFFFFFFLL;
  else
    v13 = v12;
  v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager proxyNameAtIndex:host:group:](self, "proxyNameAtIndex:host:group:", v13, v9, a5));
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v14);
}
