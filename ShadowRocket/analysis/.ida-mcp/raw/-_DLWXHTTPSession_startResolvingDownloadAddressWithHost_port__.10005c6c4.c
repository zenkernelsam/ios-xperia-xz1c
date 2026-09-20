// -[DLWXHTTPSession startResolvingDownloadAddressWithHost:port:] @ 0x10005c6c4 size=0x340
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTPSession startResolvingDownloadAddressWithHost:port:](
        DLWXHTTPSession *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  void *v4; // x22
  id v6; // x19
  void *v7; // x21
  DLWXHTTPConfig *v8; // x23
  id v9; // x22
  NSData *v10; // x22
  NSUInteger v11; // x23
  DLWLogger *v12; // x22
  DLWXHTTPConfig *v13; // x23
  DLWXHTTPSession *v14; // x0
  __int64 v15; // x2
  id v16; // x21
  NSData *v17; // x21
  _BOOL8 v18; // x22
  DLWLogger *v19; // x22
  DLWXHTTPConfig *v20; // x23
  DLWSocketAddress *v21; // x22
  DLWDNSTunnel *v22; // x23
  OS_dispatch_queue *v23; // x20
  _QWORD v24[4]; // [xsp+20h] [xbp-70h] BYREF
  id v25; // [xsp+40h] [xbp-50h]
  id v26; // [xsp+48h] [xbp-48h] BYREF
  __int16 v27; // [xsp+50h] [xbp-40h]
  id location; // [xsp+58h] [xbp-38h] BYREF

  v4 = (void *)a4;
  v6 = objc_retain(a3);
  v7 = v4;
  if ( !(_DWORD)v4 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
    v7 = (void *)-[DLWXHTTPConfig port](v8, "port");
    objc_release(v8);
  }
  if ( !objc_msgSend(v6, "length") )
  {
    v16 = objc_retainAutoreleasedReturnValue(
            -[DLWXHTTPSession downloadAddressFromCurrentAddressWithPort:](
              self,
              "downloadAddressFromCurrentAddressWithPort:",
              v4));
    -[DLWXHTTPSession setDownloadAddress:](self, "setDownloadAddress:", v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadAddress](self, "downloadAddress"));
    v18 = -[NSData length](v17, "length") != 0;
    objc_release(v17);
    v14 = self;
    v15 = v18;
LABEL_10:
    -[DLWXHTTPSession finishResolvingDownloadAddress:](v14, "finishResolvingDownloadAddress:", v15);
    goto LABEL_17;
  }
  if ( -[DLWXHTTPSession downloadTargetHostMatchesCurrentAddressHost:](
         self,
         "downloadTargetHostMatchesCurrentAddressHost:",
         v6) )
  {
    v9 = objc_retainAutoreleasedReturnValue(
           -[DLWXHTTPSession downloadAddressFromCurrentAddressWithPort:](
             self,
             "downloadAddressFromCurrentAddressWithPort:",
             v7));
    -[DLWXHTTPSession setDownloadAddress:](self, "setDownloadAddress:", v9);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession downloadAddress](self, "downloadAddress"));
    v11 = -[NSData length](v10, "length");
    objc_release(v10);
    if ( v11 )
    {
      if ( byte_100804E10 )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
        -[DLWLogger log:format:](
          v12,
          "log:format:",
          3,
          CFSTR("xhttp http %u session reuse download target %@:%hu"),
          -[DLWXHTTPConfig httpVersion](v13, "httpVersion"),
          v6,
          v7);
        objc_release(v13);
        objc_release(v12);
      }
      v14 = self;
      v15 = 1;
      goto LABEL_10;
    }
    if ( byte_100804E10 )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
      -[DLWLogger log:format:](
        v19,
        "log:format:",
        3,
        CFSTR("xhttp http %u session fail to reuse download target %@:%hu"),
        -[DLWXHTTPConfig httpVersion](v20, "httpVersion"),
        v6,
        v7);
      objc_release(v20);
      objc_release(v19);
    }
  }
  v21 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v6, v7));
  if ( v21 )
  {
    -[DLWXHTTPSession setDownloadAddress:](self, "setDownloadAddress:", v21);
    -[DLWXHTTPSession finishResolvingDownloadAddress:](self, "finishResolvingDownloadAddress:", 1);
  }
  else
  {
    -[DLWXHTTPSession setResolvingDownloadAddress:](self, "setResolvingDownloadAddress:", 1);
    objc_initWeak(&location, self);
    v22 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    v24[0] = _NSConcreteStackBlock;
    v24[1] = 3254779904LL;
    v24[2] = sub_10005CA28;
    v24[3] = &unk_100719C48;
    objc_copyWeak(&v26, &location);
    v27 = (__int16)v7;
    v25 = objc_retain(v6);
    -[DLWDNSTunnel lookup:options:queue:block:](v22, "lookup:options:queue:block:", v25, 10, v23, v24);
    objc_release(v23);
    objc_release(v22);
    objc_release(v25);
    objc_destroyWeak(&v26);
    objc_destroyWeak(&location);
  }
  objc_release(v21);
LABEL_17:
  objc_release(v6);
}