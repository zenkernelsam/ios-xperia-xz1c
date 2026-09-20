// -[DLWCert certs] @ 0x10018fd20
id __cdecl -[DLWCert certs](DLWCert *self, SEL a2)
{
  id v3; // x21
  void *v4; // x19
  NSArray *v5; // x21
  NSArray *v6; // x0
  NSArray *v7; // x21
  NSArray *v8; // x20
  id v9; // x22
  NSString *v10; // x21

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "tlsLibrary"));
  objc_release(v3);
  if ( !(unsigned int)objc_msgSend(v4, "isEqualToString:", CFSTR("OpenSSL")) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWCert secCerts](self, "secCerts"));
    objc_release(v7);
    if ( v7 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWCert secCerts](self, "secCerts"));
      goto LABEL_6;
    }
LABEL_7:
    v9 = objc_retainAutoreleasedReturnValue(-[DLWCert file](self, "file"));
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithContentsOfFile:encoding:error:](
              &OBJC_CLASS___NSString,
              "stringWithContentsOfFile:encoding:error:",
              v9,
              4,
              0));
    objc_release(v9);
    v8 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWCert parseCertsWithString:](self, "parseCertsWithString:", v10));
    objc_release(v10);
    goto LABEL_8;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWCert openCerts](self, "openCerts"));
  objc_release(v5);
  if ( !v5 )
    goto LABEL_7;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWCert openCerts](self, "openCerts"));
LABEL_6:
  v8 = v6;
LABEL_8:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
