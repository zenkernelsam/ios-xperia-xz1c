// -[DLWServerECH initWithString:] @ 0x1001a4398
DLWServerECH *__cdecl -[DLWServerECH initWithString:](DLWServerECH *self, SEL a2, id a3)
{
  __CFString *v4; // x19
  DLWServerECH *v5; // x0
  DLWServerECH *v6; // x20
  __int64 v7; // x0
  __CFString *v8; // x0
  __CFString *v9; // x22
  NSCharacterSet *v10; // x23
  __CFString *v11; // x21
  __CFString *v12; // x1
  char *v13; // x22
  NSString *rawValue; // x0
  NSString *v15; // x0
  NSString *lookupHost; // x8
  NSString *resolver; // x0
  NSString *v18; // x0
  NSString *cacheKey; // x8
  NSString *v20; // x0
  DLWServerECH *v21; // x0
  __int64 v22; // x8
  char *v23; // x0
  char *v24; // x24
  char *v26; // x23
  NSString *v27; // x22
  NSCharacterSet *v28; // x25
  NSString *v29; // x26
  NSString *v30; // x22
  NSString *v31; // x25
  NSCharacterSet *v32; // x26
  NSString *v33; // x24
  NSString *v34; // x0
  NSString *v35; // x8
  NSData *v36; // x0
  NSData *staticConfig; // x8
  DLWServerECH *v38; // x0
  DLWServerECH *v40; // x0
  NSString *v41; // x23
  NSCharacterSet *v42; // x24
  NSString *v43; // x0
  NSString *v44; // x8
  NSString *v45; // x0
  NSString *v46; // x8
  DLWServerECH *v47; // x0
  NSString *v48; // x0
  DLWServerECH *v49; // x0
  objc_super v50; // [xsp+10h] [xbp-60h] BYREF

  v4 = (__CFString *)objc_retain(a3);
  v50.receiver = self;
  v50.super_class = (Class)&OBJC_CLASS___DLWServerECH;
  v5 = -[DLWServerECH init](&v50, "init");
  v6 = v5;
  if ( v5 )
  {
    if ( v4 )
    {
      v7 = objc_opt_class(&OBJC_CLASS___NSString);
      if ( (objc_opt_isKindOfClass(v4, v7) & 1) != 0 )
        v8 = v4;
      else
        v8 = &stru_100735290;
      v9 = objc_retain(v8);
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                &OBJC_CLASS___NSCharacterSet,
                "whitespaceAndNewlineCharacterSet"));
      v11 = objc_retainAutoreleasedReturnValue(-[__CFString stringByTrimmingCharactersInSet:](v9, "stringByTrimmingCharactersInSet:", v10));
      objc_release(v9);
      objc_release(v10);
      if ( v11 )
        v12 = v11;
      else
        v12 = &stru_100735290;
      objc_storeStrong((id *)&v6->_rawValue, v12);
      if ( !-[NSString length](v6->_rawValue, "length") )
      {
        v6->_mode = 0;
        goto LABEL_30;
      }
      if ( -[NSString caseInsensitiveCompare:](v6->_rawValue, "caseInsensitiveCompare:", CFSTR("auto")) == NSOrderedSame )
      {
        v22 = 1;
        goto LABEL_29;
      }
      v13 = (char *)-[NSString rangeOfString:](v6->_rawValue, "rangeOfString:", CFSTR("://"));
      rawValue = v6->_rawValue;
      if ( v13 == (char *)0x7FFFFFFFFFFFFFFFLL )
      {
        if ( -[NSString containsString:](rawValue, "containsString:", CFSTR(".")) )
        {
          v6->_mode = 3;
          v15 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v6->_rawValue, "lowercaseString"));
          lookupHost = v6->_lookupHost;
          v6->_lookupHost = v15;
          objc_release(lookupHost);
          resolver = v6->_resolver;
          v6->_resolver = (NSString *)&stru_100735290;
          objc_release(resolver);
          v18 = objc_retainAutoreleasedReturnValue(
                  +[NSString stringWithFormat:](
                    &OBJC_CLASS___NSString,
                    "stringWithFormat:",
                    CFSTR("ech:%@:%@"),
                    v6->_resolver,
                    v6->_lookupHost));
          cacheKey = v6->_cacheKey;
          v6->_cacheKey = v18;
          objc_release(cacheKey);
LABEL_30:
          v38 = objc_retain(v6);
LABEL_31:
          objc_release(v11);
          goto LABEL_32;
        }
        v36 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v6->_rawValue));
        staticConfig = v6->_staticConfig;
        v6->_staticConfig = v36;
        objc_release(staticConfig);
        if ( !v6->_staticConfig )
          goto LABEL_30;
        v22 = 2;
LABEL_29:
        v6->_mode = v22;
        goto LABEL_30;
      }
      v23 = (char *)-[NSString rangeOfString:](rawValue, "rangeOfString:", CFSTR("+"));
      v24 = v23;
      if ( v23 >= v13 || v23 == (char *)0x7FFFFFFFFFFFFFFFLL )
        v26 = 0;
      else
        v26 = v23 + 1;
      v27 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v6->_rawValue, "substringWithRange:", v26, v13 - v26));
      v28 = objc_retainAutoreleasedReturnValue(
              +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                &OBJC_CLASS___NSCharacterSet,
                "whitespaceAndNewlineCharacterSet"));
      v29 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v27, "stringByTrimmingCharactersInSet:", v28));
      objc_release(v27);
      objc_release(v28);
      v30 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v29, "lowercaseString"));
      objc_release(v29);
      if ( !(unsigned int)objc_msgSend((id)objc_opt_class(v6), "supportsResolverScheme:", v30) )
      {
        v40 = objc_retain(v6);
LABEL_40:
        objc_release(v30);
        goto LABEL_31;
      }
      if ( v26 )
      {
        v31 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v6->_rawValue, "substringToIndex:", v24));
        v32 = objc_retainAutoreleasedReturnValue(
                +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                  &OBJC_CLASS___NSCharacterSet,
                  "whitespaceAndNewlineCharacterSet"));
        v33 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v31, "stringByTrimmingCharactersInSet:", v32));
        objc_release(v31);
        objc_release(v32);
        if ( !-[NSString length](v33, "length") )
        {
          v49 = objc_retain(v6);
          v48 = v33;
LABEL_39:
          objc_release(v48);
          goto LABEL_40;
        }
        v34 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v33, "lowercaseString"));
        v35 = v6->_lookupHost;
        v6->_lookupHost = v34;
        objc_release(v35);
        objc_release(v33);
      }
      else
      {
        v6->_needsHost = 1;
      }
      v41 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v6->_rawValue, "substringFromIndex:", v26));
      v42 = objc_retainAutoreleasedReturnValue(
              +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                &OBJC_CLASS___NSCharacterSet,
                "whitespaceAndNewlineCharacterSet"));
      v43 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v41, "stringByTrimmingCharactersInSet:", v42));
      v44 = v6->_resolver;
      v6->_resolver = v43;
      objc_release(v44);
      objc_release(v42);
      if ( !v6->_needsHost )
      {
        v45 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("ech:%@:%@"),
                  v6->_resolver,
                  v6->_lookupHost));
        v46 = v6->_cacheKey;
        v6->_cacheKey = v45;
        objc_release(v46);
        v6->_mode = 3;
      }
      v47 = objc_retain(v6);
      v48 = v41;
      goto LABEL_39;
    }
    v20 = v5->_rawValue;
    v6->_rawValue = (NSString *)&stru_100735290;
    objc_release(v20);
    v6->_mode = 0;
    v21 = objc_retain(v6);
  }
LABEL_32:
  objc_release(v4);
  objc_release(v6);
  return v6;
}
