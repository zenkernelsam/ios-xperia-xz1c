// -[DLWRegexRule pcreExecuteWithString:macthed:] @ 0x1001011fc
id __cdecl -[DLWRegexRule pcreExecuteWithString:macthed:](DLWRegexRule *self, SEL a2, id a3, bool *a4)
{
  id v6; // x19
  void *v7; // x0
  unsigned __int64 v8; // x24
  unsigned __int64 v9; // x21
  __int64 v10; // x26
  id v11; // x20
  real_pcre *re; // x25
  pcre_extra *extra; // x27
  _OWORD *v14; // x23
  __int64 v15; // x7
  int v16; // w0
  int v17; // w25
  int v18; // w27
  void *v19; // x0
  void *v20; // x21
  NSString *v21; // x21
  NSString *v22; // x23
  unsigned __int8 v23; // w25
  NSString *v24; // x21
  NSUInteger v25; // x23
  unsigned __int64 v26; // x26
  NSString *v27; // x23
  void *v28; // x21
  unsigned __int64 v29; // x21
  NSString *v30; // x23
  NSUInteger v31; // x25
  NSString *v32; // x23
  unsigned int v33; // w25
  int v34; // w8
  unsigned __int64 v35; // x23
  __int64 v36; // x26
  void *v37; // x23
  NSString *v38; // x21
  NSUInteger v39; // x23
  void *v40; // x21
  void *v41; // x21
  bool *v43; // [xsp+10h] [xbp-F0h]
  void *v44; // [xsp+18h] [xbp-E8h]
  _OWORD v45[7]; // [xsp+20h] [xbp-E0h] BYREF
  __int64 v46; // [xsp+90h] [xbp-70h]

  v6 = objc_retain(a3);
  v46 = 0;
  memset(v45, 0, sizeof(v45));
  v44 = objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  v7 = objc_msgSend(v6, "lengthOfBytesUsingEncoding:", 4);
  if ( !v7 )
  {
    v11 = 0;
LABEL_42:
    v41 = 0;
    *a4 = 0;
    goto LABEL_43;
  }
  v8 = (unsigned __int64)v7;
  v43 = a4;
  v9 = 0;
  v10 = 0;
  v11 = 0;
  do
  {
    re = self->re;
    extra = self->extra;
    v14 = -[DLWRegexRule isRewrite](self, "isRewrite") ? v45 : 0LL;
    v15 = -[DLWRegexRule isRewrite](self, "isRewrite") ? 30LL : 0LL;
    v16 = pcre_exec(re, extra, v44, v8, v10, 0, v14, v15);
    if ( v16 < 0 )
      break;
    v17 = v16;
    if ( !-[DLWRegexRule isRewrite](self, "isRewrite") )
    {
      -[DLWRegexRule setUrl:](self, "setUrl:", v6);
      v41 = 0;
      *v43 = 1;
      goto LABEL_43;
    }
    if ( v17 )
      v18 = v17;
    else
      v18 = 10;
    if ( !v11 )
      v11 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
    if ( SLODWORD(v45[0]) > (int)v10 )
    {
      v19 = objc_msgSend(v6, "length");
      if ( (unsigned __int64)v19 >= SLODWORD(v45[0]) )
      {
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringWithRange:", v9, SLODWORD(v45[0]) - (__int64)(int)v10));
        objc_msgSend(v11, "appendString:", v20);
        objc_release(v20);
      }
    }
    v21 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
    if ( !-[NSString isEqualToString:](v21, "isEqualToString:", CFSTR("_")) )
    {
      v22 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
      v23 = -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("-"));
      objc_release(v22);
      objc_release(v21);
      if ( (v23 & 1) != 0 )
        goto LABEL_34;
      v24 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
      v25 = -[NSString length](v24, "length");
      objc_release(v24);
      if ( !v25 )
        goto LABEL_34;
      v26 = 0;
      while ( 2 )
      {
        v27 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
        v28 = (void *)-[NSString characterAtIndex:](v27, "characterAtIndex:", v26);
        objc_release(v27);
        if ( (_DWORD)v28 == 36 )
        {
          v29 = v26 + 1;
          v30 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
          v31 = -[NSString length](v30, "length");
          objc_release(v30);
          if ( v26 + 1 < v31 )
          {
            v32 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
            v33 = -[NSString characterAtIndex:](v32, "characterAtIndex:", v26 + 1);
            objc_release(v32);
            v34 = v33 - 48;
            if ( v33 - 48 <= 9 && v34 < v18 )
            {
              v35 = *((int *)v45 + ((2 * (v34 & 0x3FFFFFFF)) | 1u));
              v36 = *((int *)v45 + (unsigned int)(2 * v34));
              if ( (unsigned __int64)objc_msgSend(v6, "length") >= v35 )
              {
                v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringWithRange:", v36, v35 - v36));
                objc_msgSend(v11, "appendString:", v37);
                objc_release(v37);
              }
            }
LABEL_33:
            v26 = v29 + 1;
            v38 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
            v39 = -[NSString length](v38, "length");
            objc_release(v38);
            if ( v26 >= v39 )
              goto LABEL_34;
            continue;
          }
          objc_msgSend(v11, "appendString:", CFSTR("$"));
        }
        else
        {
          objc_msgSend(v11, "appendFormat:", CFSTR("%C"), v28);
        }
        break;
      }
      v29 = v26;
      goto LABEL_33;
    }
    objc_release(v21);
LABEL_34:
    v10 = DWORD1(v45[0]);
    v9 = SDWORD1(v45[0]);
  }
  while ( v8 > SDWORD1(v45[0]) );
  if ( !(_DWORD)v10 )
  {
    a4 = v43;
    goto LABEL_42;
  }
  *v43 = 1;
  -[DLWRegexRule setUrl:](self, "setUrl:", v6);
  if ( (unsigned __int64)objc_msgSend(v6, "length") > v9 )
  {
    v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringFromIndex:", v9));
    objc_msgSend(v11, "appendString:", v40);
    objc_release(v40);
  }
  v11 = objc_retain(v11);
  v41 = v11;
LABEL_43:
  objc_release(v11);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v41);
}
