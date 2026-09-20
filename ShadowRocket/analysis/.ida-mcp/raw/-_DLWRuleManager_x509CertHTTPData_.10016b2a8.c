// -[DLWRuleManager x509CertHTTPData] @ 0x10016b2a8
id __cdecl -[DLWRuleManager x509CertHTTPData](DLWRuleManager *self, SEL a2)
{
  id v2; // x20
  void *v3; // x19
  NSFileManager *v4; // x20
  void *v5; // x21
  unsigned __int8 v6; // w22
  NSFileManager *v7; // x22
  void *v8; // x23
  NSDictionary *v9; // x20
  id v10; // x21
  DLWLogger *v11; // x22
  NSMutableData *v12; // x24
  DLWLogger *v13; // x20
  double v14; // d0
  DLWLogger *v15; // x23
  NSFileManager *v16; // x23
  NSFileManager *v17; // x24
  DLWLogger *v18; // x24
  DLWLogger *v19; // x25
  id v21; // [xsp+8h] [xbp-48h] BYREF

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "URLByAppendingPathComponent:", CFSTR("ce.rt")));
  objc_release(v2);
  v4 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
  v6 = -[NSFileManager fileExistsAtPath:](v4, "fileExistsAtPath:", v5);
  objc_release(v5);
  objc_release(v4);
  if ( (v6 & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
    v21 = 0;
    v9 = objc_retainAutoreleasedReturnValue(-[NSFileManager attributesOfItemAtPath:error:](v7, "attributesOfItemAtPath:error:", v8, &v21));
    v10 = objc_retain(v21);
    objc_release(v8);
    objc_release(v7);
    if ( v10 )
    {
      if ( byte_100804E10 != 1 )
      {
        v12 = 0;
LABEL_23:
        objc_release(v9);
        objc_release(v10);
        goto LABEL_24;
      }
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("cert manager failed to read cert => %@"), v10);
      v12 = 0;
LABEL_22:
      objc_release(v11);
      goto LABEL_23;
    }
    v11 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", NSFileCreationDate));
    -[DLWLogger timeIntervalSinceNow](v11, "timeIntervalSinceNow");
    if ( v14 < -300.0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("cert manager ca cert has expired "));
        objc_release(v15);
      }
      v16 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      -[NSFileManager removeItemAtURL:error:](v16, "removeItemAtURL:error:", v3, 0);
      goto LABEL_12;
    }
    v16 = objc_retainAutoreleasedReturnValue(+[NSData dataWithContentsOfURL:](&OBJC_CLASS___NSData, "dataWithContentsOfURL:", v3));
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      -[NSFileManager removeItemAtURL:error:](v17, "removeItemAtURL:error:", v3, 0);
      objc_release(v17);
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("cert manager remove cert file"));
        objc_release(v18);
      }
      v19 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("HTTP/1.1 200 OK\r\nContent-Type: application/x-x509-ca-cert\r\nConnection: close\r\nContent-Length: %lu\r\n\r\n"),
                -[NSFileManager length](v16, "length")));
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSMutableData dataWithCapacity:](
                &OBJC_CLASS___NSMutableData,
                "dataWithCapacity:",
                (char *)-[DLWLogger length](v19, "length") + (_QWORD)-[NSFileManager length](v16, "length")));
      -[NSMutableData appendBytes:length:](
        v12,
        "appendBytes:length:",
        -[DLWLogger UTF8String](objc_retainAutorelease(v19), "UTF8String"),
        -[DLWLogger length](v19, "length"));
      -[NSMutableData appendData:](v12, "appendData:", v16);
    }
    else
    {
      if ( byte_100804E10 != 1 )
      {
LABEL_12:
        v12 = 0;
LABEL_21:
        objc_release(v16);
        goto LABEL_22;
      }
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v19, "log:format:", 3, CFSTR("cert manager failed to read cert"));
      v12 = 0;
    }
    objc_release(v19);
    goto LABEL_21;
  }
  if ( byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("cert manager cert file is not found"));
    objc_release(v13);
  }
  v12 = 0;
LABEL_24:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v12);
}
