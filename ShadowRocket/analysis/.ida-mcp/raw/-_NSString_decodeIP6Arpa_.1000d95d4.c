// -[NSString decodeIP6Arpa] @ 0x1000d95d4
id __cdecl -[NSString decodeIP6Arpa](NSString *self, SEL a2)
{
  NSString *v3; // x19
  NSArray *v4; // x20
  NSString *v5; // x22
  NSMutableString *v7; // x21
  __int64 v8; // x0
  unsigned __int64 v9; // x22
  __int64 v10; // x27
  __int64 v11; // x8
  __int64 v12; // x28
  id v13; // x25
  unsigned int v14; // w0
  __darwin_ct_rune_t v15; // w26
  _QWORD v16[2]; // [xsp+10h] [xbp-A0h] BYREF
  char v17[16]; // [xsp+20h] [xbp-90h] BYREF
  _WORD v18[15]; // [xsp+30h] [xbp-80h] BYREF

  if ( !-[NSString hasSuffix:](self, "hasSuffix:", CFSTR(".ip6.arpa")) )
    return objc_autoreleaseReturnValue(0);
  v3 = objc_retainAutoreleasedReturnValue(
         -[NSString substringToIndex:](
           self,
           "substringToIndex:",
           (_BYTE *)-[NSString length](self, "length") - (_BYTE *)objc_msgSend(CFSTR(".ip6.arpa"), "length")));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString componentsSeparatedByString:](v3, "componentsSeparatedByString:", CFSTR(".")));
  if ( -[NSArray count](v4, "count") >= 0x20 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableString stringWithCapacity:](&OBJC_CLASS___NSMutableString, "stringWithCapacity:", 39));
    v8 = -[NSArray count](v4, "count");
    v9 = v8 - 1;
    if ( v8 >= 1 )
    {
      v10 = 0;
      v11 = 31;
      if ( v9 < 0x1F )
        v11 = v8 - 1;
      v12 = v11 + 1;
      while ( 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(-[NSArray objectAtIndexedSubscript:](v4, "objectAtIndexedSubscript:", v9));
        if ( objc_msgSend(v13, "length") != (void *)1 )
          break;
        v14 = (unsigned int)objc_msgSend(v13, "characterAtIndex:", 0);
        if ( v14 > 0x7F )
          break;
        v15 = v14;
        if ( (_DefaultRuneLocale.__runetype[v14] & 0x10000) == 0 )
          break;
        if ( v10 )
        {
          if ( (v10 & 3) == 0 )
            -[NSMutableString appendString:](v7, "appendString:", CFSTR(":"));
        }
        -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("%c"), __tolower(v15));
        objc_release(v13);
        ++v10;
        --v9;
        if ( v12 == v10 )
          goto LABEL_16;
      }
      objc_release(v13);
      goto LABEL_20;
    }
LABEL_16:
    v16[0] = 0;
    v16[1] = 0;
    v5 = 0;
    if ( inet_pton(30, (const char *)-[NSMutableString UTF8String](objc_retainAutorelease(v7), "UTF8String"), v16) == 1 )
    {
      *(_OWORD *)v17 = 0u;
      memset(v18, 0, sizeof(v18));
      if ( !inet_ntop(30, v16, v17, 0x2Eu) )
      {
LABEL_20:
        v5 = 0;
        goto LABEL_21;
      }
      v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v17));
    }
LABEL_21:
    objc_release(v7);
    goto LABEL_22;
  }
  v5 = 0;
LABEL_22:
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
