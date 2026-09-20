// -[DLWCert parseCertsWithString:] @ 0x10018f484
id __cdecl -[DLWCert parseCertsWithString:](DLWCert *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  char *v6; // x0
  __int64 v7; // x1
  NSArray *v8; // x22
  char *v9; // x21
  void *v10; // x20
  void *v11; // x21
  NSData *v12; // x23
  id v13; // x25
  void *v14; // x24
  id v15; // x25
  NSArray *v16; // x0
  id v17; // x25

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4
    && (v6 = (char *)objc_msgSend(v4, "rangeOfString:options:", CFSTR(":"), 4), v6 != (char *)0x7FFFFFFFFFFFFFFFLL) )
  {
    v9 = v6;
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringFromIndex:", &v6[v7]));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringToIndex:", v9));
    if ( v10 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v10));
      if ( v12 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "tlsLibrary"));
        objc_release(v13);
        if ( (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("OpenSSL")) )
        {
          v15 = objc_retainAutoreleasedReturnValue(-[DLWCert parseOpenSSLData:password:](self, "parseOpenSSLData:password:", v12, v11));
          -[DLWCert setOpenCerts:](self, "setOpenCerts:", v15);
          objc_release(v15);
          v16 = objc_retainAutoreleasedReturnValue(-[DLWCert openCerts](self, "openCerts"));
        }
        else
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWCert parseSecData:password:](self, "parseSecData:password:", v12, v11));
          -[DLWCert setSecCerts:](self, "setSecCerts:", v17);
          objc_release(v17);
          v16 = objc_retainAutoreleasedReturnValue(-[DLWCert secCerts](self, "secCerts"));
        }
        v8 = v16;
        objc_release(v14);
      }
      else
      {
        v8 = (NSArray *)objc_retain(__NSArray0__);
      }
      objc_release(v12);
    }
    else
    {
      v8 = (NSArray *)objc_retain(__NSArray0__);
    }
    objc_release(v11);
    objc_release(v10);
  }
  else
  {
    v8 = (NSArray *)objc_retain(__NSArray0__);
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
