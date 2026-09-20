// -[DLWRuleManager subjectNameWithHostname:] @ 0x100169e58
id __cdecl -[DLWRuleManager subjectNameWithHostname:](DLWRuleManager *self, SEL a2, id a3)
{
  id v3; // x19
  NSString *v4; // x20
  unsigned __int64 v5; // x20
  int v6; // w21
  unsigned int v7; // w22
  unsigned int v8; // w0
  void *v9; // x21
  void *v10; // x22

  v3 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v3, "maybeIpAddress") & 1) == 0 )
  {
    if ( objc_msgSend(v3, "length") )
    {
      v5 = 0;
      v6 = 0;
      v7 = 0;
      do
      {
        v8 = (unsigned int)objc_msgSend(v3, "characterAtIndex:", v5);
        if ( v8 == 46 )
          ++v7;
        if ( v8 == 46 && v6 == 0 )
          v6 = v5;
        ++v5;
      }
      while ( (unsigned __int64)objc_msgSend(v3, "length") > v5 );
      if ( v7 == 2 )
      {
        if ( ((unsigned int)objc_msgSend(v3, "hasSuffix:", CFSTR(".com")) & 1) == 0 )
          goto LABEL_12;
      }
      else if ( v7 < 3 )
      {
        goto LABEL_12;
      }
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringFromIndex:", v6));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "lowercaseString"));
      v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("DNS:*%@"), v10));
      objc_release(v10);
      goto LABEL_15;
    }
LABEL_12:
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "lowercaseString"));
    v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("DNS:%@"), v9));
LABEL_15:
    objc_release(v9);
    goto LABEL_16;
  }
  v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("IP:%@"), v3));
LABEL_16:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
