// +[DLWMieruTrafficPattern decodeTrafficPatternData:] @ 0x1000c4390
id __cdecl +[DLWMieruTrafficPattern decodeTrafficPatternData:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  NSCharacterSet *v5; // x21
  void *v6; // x20
  void *v7; // x21
  void *v8; // x22
  __int64 i; // x23

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 && objc_msgSend(v3, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSCharacterSet whitespaceAndNewlineCharacterSet](
             &OBJC_CLASS___NSCharacterSet,
             "whitespaceAndNewlineCharacterSet"));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByTrimmingCharactersInSet:", v5));
    objc_release(v5);
    if ( objc_msgSend(v6, "length") )
    {
      v7 = objc_msgSend(v6, "mutableCopy");
      objc_msgSend(
        v7,
        "replaceOccurrencesOfString:withString:options:range:",
        CFSTR("-"),
        CFSTR("+"),
        0,
        0,
        objc_msgSend(v7, "length"));
      objc_msgSend(
        v7,
        "replaceOccurrencesOfString:withString:options:range:",
        CFSTR("_"),
        CFSTR("/"),
        0,
        0,
        objc_msgSend(v7, "length"));
      v8 = 0;
      if ( ((unsigned __int64)objc_msgSend(v7, "length") & 3) != 1 )
      {
        for ( i = -(__int64)objc_msgSend(v7, "length") & 3; i; --i )
          objc_msgSend(v7, "appendString:", CFSTR("="));
        v8 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSData), "initWithBase64EncodedString:options:", v7, 0);
      }
      objc_release(v7);
    }
    else
    {
      v8 = 0;
    }
    objc_release(v6);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v8);
}
