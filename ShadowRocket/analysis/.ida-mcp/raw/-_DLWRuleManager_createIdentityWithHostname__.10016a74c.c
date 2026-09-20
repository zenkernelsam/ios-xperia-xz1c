// -[DLWRuleManager createIdentityWithHostname:] @ 0x10016a74c
__SecIdentity *__cdecl -[DLWRuleManager createIdentityWithHostname:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMitmItem *v5; // x20
  const __CFData *v6; // x20
  DLWMitmItem *v7; // x22
  NSString *v8; // x21
  NSDictionary *v9; // x22
  OSStatus v10; // w0
  OSStatus v11; // w23
  DLWLogger *v12; // x24
  __CFString *v13; // x23
  DLWLogger *v14; // x0
  __SecIdentity *v15; // x23
  DLWLogger *v16; // x20
  DLWLogger *v17; // x21
  const __CFDictionary *ValueAtIndex; // x0
  const void *Value; // x0
  DLWLogger *v21; // x23
  CFArrayRef items; // [xsp+10h] [xbp-50h] BYREF
  CFStringRef v23; // [xsp+18h] [xbp-48h] BYREF
  NSString *v24; // [xsp+20h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  items = 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitm](self, "mitm"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = (const __CFData *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager generateLeafCertWithHostname:](self, "generateLeafCertWithHostname:", v4));
    if ( !v6 )
    {
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("cert manager mitm create leaf cert error => %@"), v4);
        objc_release(v17);
      }
      v15 = 0;
      goto LABEL_19;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitm](self, "mitm"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMitmItem passphrase](v7, "passphrase"));
    objc_release(v7);
    v23 = kSecImportExportPassphrase;
    v24 = v8;
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             &v24,
             &v23,
             1));
    v10 = SecPKCS12Import(v6, (CFDictionaryRef)v9, &items);
    if ( v10 )
    {
      if ( byte_100804E10 == 1 )
      {
        v11 = v10;
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = (__CFString *)SecCopyErrorMessageString(v11, 0);
        -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("cert manager mitm create leaf cert error => %@"), v13);
        objc_release(v13);
        v14 = v12;
LABEL_6:
        objc_release(v14);
      }
    }
    else
    {
      if ( CFArrayGetCount(items) >= 1 )
      {
        ValueAtIndex = (const __CFDictionary *)CFArrayGetValueAtIndex(items, 0);
        Value = CFDictionaryGetValue(ValueAtIndex, kSecImportItemIdentity);
        v15 = (__SecIdentity *)CFRetain(Value);
        goto LABEL_16;
      }
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v21,
          "log:format:",
          3,
          CFSTR("cert manager mitm create leaf cert error => no kSecImportItemIdentity"));
        v14 = v21;
        goto LABEL_6;
      }
    }
    v15 = 0;
LABEL_16:
    if ( items )
      CFRelease(items);
    objc_release(v9);
    objc_release(v8);
LABEL_19:
    objc_release(v6);
    goto LABEL_20;
  }
  if ( byte_100804E10 == 1 )
  {
    v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("cert manager mitm root cert error"));
    objc_release(v16);
  }
  v15 = 0;
LABEL_20:
  objc_release(v4);
  return v15;
}
