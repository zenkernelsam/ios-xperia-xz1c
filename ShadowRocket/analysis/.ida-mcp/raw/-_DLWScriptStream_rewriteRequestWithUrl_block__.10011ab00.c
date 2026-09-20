// -[DLWScriptStream rewriteRequestWithUrl:block:] @ 0x10011ab00
void __cdecl -[DLWScriptStream rewriteRequestWithUrl:block:](DLWScriptStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, NSString *, void *); // x20
  NSString *v8; // x22
  const char *v9; // x22
  size_t v10; // x0
  void *v11; // x22
  unsigned __int64 v12; // x23
  void *v13; // x23
  NSString *v14; // x24
  void *v15; // x25
  NSString *v16; // x24
  NSString *v17; // x24
  __int64 v18; // x2
  int v19; // w25
  __int64 v20; // x2
  __int128 v21; // [xsp+0h] [xbp-60h] BYREF
  __int128 v22; // [xsp+10h] [xbp-50h]

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(id, NSString *, void *))objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  -[DLWScriptStream setLastUrl:](self, "setLastUrl:", v8);
  objc_release(v8);
  -[DLWScriptStream setUrl:](self, "setUrl:", v6);
  -[DLWScriptStream setLastPort:](self, "setLastPort:", -[DLWScriptStream port](self, "port"));
  v9 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  v21 = 0u;
  v22 = 0u;
  v10 = strlen(v9);
  urlparse_parse_url(v9, v10, 0, &v21);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringWithRange:", WORD4(v21), WORD5(v21), (_QWORD)v21));
  v12 = (unsigned __int16)v22;
  if ( (unsigned __int64)objc_msgSend(v6, "length") <= v12 )
    v13 = 0;
  else
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringFromIndex:", (unsigned __int16)v22));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  v15 = objc_msgSend(v11, "caseInsensitiveCompare:", v14);
  objc_release(v14);
  if ( v15 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x8000);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[DLWScriptStream setLastHost:](self, "setLastHost:", v16);
    objc_release(v16);
    -[DLWScriptStream setHost:](self, "setHost:", v11);
    -[DLWScriptStream setDomain:](self, "setDomain:", 0);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  }
  else
  {
    v17 = 0;
  }
  if ( (unsigned int)objc_msgSend(v6, "hasPrefix:", CFSTR("https")) )
  {
    if ( WORD1(v21) )
      v18 = WORD1(v21);
    else
      v18 = 443;
    -[DLWScriptStream setPort:](self, "setPort:", v18);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x1000) != 0 )
    {
      v19 = 0x40000;
LABEL_18:
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | v19);
    }
  }
  else
  {
    if ( WORD1(v21) )
      v20 = WORD1(v21);
    else
      v20 = 80;
    -[DLWScriptStream setPort:](self, "setPort:", v20);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x1000) == 0 )
    {
      v19 = 0x10000;
      goto LABEL_18;
    }
  }
  v7[2](v7, v17, v13);
  objc_release(v11);
  objc_release(v17);
  objc_release(v13);
  objc_release(v7);
  objc_release(v6);
}
