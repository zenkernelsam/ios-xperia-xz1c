// -[DLWRuleManager loadIdentityItemsWithHostname:subjectName:mitm:] @ 0x10016ab44
void __cdecl -[DLWRuleManager loadIdentityItemsWithHostname:subjectName:mitm:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  const __CFData *v11; // x22
  __CFString *v12; // x24
  __int64 v13; // x1
  void *v14; // x26
  const __CFString *v15; // x8
  NSArray *v16; // x25
  DLWLogger *v17; // x24
  NSDictionary *v18; // x25
  OSStatus v19; // w0
  __int64 v20; // x1
  OSStatus v21; // w26
  DLWLogger *v22; // x27
  __CFString *v23; // x26
  const __CFDictionary *ValueAtIndex; // x0
  const void *Value; // x0
  void *v26; // x27
  NSArray *v27; // x28
  CFArrayRef items; // [xsp+8h] [xbp-88h] BYREF
  void *v29; // [xsp+10h] [xbp-80h] BYREF
  CFStringRef v30; // [xsp+18h] [xbp-78h] BYREF
  __CFString *v31; // [xsp+20h] [xbp-70h] BYREF
  _QWORD v32[2]; // [xsp+28h] [xbp-68h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  items = 0;
  v11 = (const __CFData *)objc_retainAutoreleasedReturnValue(
                            -[DLWRuleManager generateLeafCertWithHostname:subjectName:mitm:](
                              self,
                              "generateLeafCertWithHostname:subjectName:mitm:",
                              v8,
                              v9,
                              v10));
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "passphrase"));
    if ( (unsigned int)objc_msgSend(v10, "openssl") )
    {
      v14 = (void *)objc_opt_new(&OBJC_CLASS___DLWCertIdentity, v13);
      objc_msgSend(v14, "setOpenssl:", 1);
      objc_msgSend(v14, "setHttp2:", objc_msgSend(v10, "http2"));
      v15 = &stru_100735290;
      if ( v12 )
        v15 = v12;
      v32[0] = v11;
      v32[1] = v15;
      v16 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v32, 2));
      objc_msgSend(v14, "setCerts:", v16);
      objc_release(v16);
      -[DLWRuleManager performWithSubjectName:identity:](self, "performWithSubjectName:identity:", v9, v14);
LABEL_21:
      objc_release(v12);
      objc_release(v14);
      goto LABEL_22;
    }
    v30 = kSecImportExportPassphrase;
    v31 = v12;
    v18 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v31,
              &v30,
              1));
    v19 = SecPKCS12Import(v11, (CFDictionaryRef)v18, &items);
    if ( v19 )
    {
      if ( byte_100804E10 == 1 )
      {
        v21 = v19;
        v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v23 = (__CFString *)SecCopyErrorMessageString(v21, 0);
        -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("cert manager mitm create leaf cert error => %@"), v23);
        objc_release(v23);
        objc_release(v22);
      }
    }
    else if ( CFArrayGetCount(items) )
    {
      ValueAtIndex = (const __CFDictionary *)CFArrayGetValueAtIndex(items, 0);
      Value = CFDictionaryGetValue(ValueAtIndex, kSecImportItemIdentity);
      v26 = (void *)CFRetain(Value);
LABEL_15:
      if ( items )
        CFRelease(items);
      if ( v26 )
      {
        v14 = (void *)objc_opt_new(&OBJC_CLASS___DLWCertIdentity, v20);
        v29 = v26;
        v27 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v29, 1));
        objc_msgSend(v14, "setCerts:", v27);
        objc_release(v27);
        objc_release(v26);
      }
      else
      {
        v14 = 0;
      }
      -[DLWRuleManager performWithSubjectName:identity:](self, "performWithSubjectName:identity:", v9, v14);
      objc_release(v18);
      goto LABEL_21;
    }
    v26 = 0;
    goto LABEL_15;
  }
  if ( byte_100804E10 == 1 )
  {
    v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("cert manager mitm create leaf cert error => %@"), v8);
    objc_release(v17);
  }
  -[DLWRuleManager performWithSubjectName:identity:](self, "performWithSubjectName:identity:", v9, 0);
LABEL_22:
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
