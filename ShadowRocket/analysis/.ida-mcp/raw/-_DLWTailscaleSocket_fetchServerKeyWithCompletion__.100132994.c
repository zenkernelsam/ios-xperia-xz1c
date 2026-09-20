// -[DLWTailscaleSocket fetchServerKeyWithCompletion:] @ 0x100132994
void __cdecl -[DLWTailscaleSocket fetchServerKeyWithCompletion:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x21
  unsigned int v6; // w23
  NSString *v7; // x20
  NSString *v8; // x22
  NSString *v9; // x23
  NSString *v10; // x21
  NSURL *v11; // x22
  NSMutableURLRequest *v12; // x23
  id v13; // x24
  NSURLSession *v14; // x24
  NSURLSessionDataTask *v15; // x25
  NSDictionary *v16; // x24
  _QWORD v17[4]; // [xsp+10h] [xbp-80h] BYREF
  id v18; // [xsp+30h] [xbp-60h]
  NSErrorUserInfoKey v19; // [xsp+38h] [xbp-58h] BYREF
  const __CFString *v20; // [xsp+40h] [xbp-50h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlURL](self, "controlURL"));
  v6 = -[NSString hasSuffix:](v5, "hasSuffix:", CFSTR("/"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlURL](self, "controlURL"));
  if ( v6 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlURL](self, "controlURL"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v7, "substringToIndex:", (char *)-[NSString length](v8, "length") - 1));
    objc_release(v8);
    objc_release(v7);
    v7 = v9;
  }
  objc_release(v5);
  v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@/key?v=%d"), v7, 121));
  v11 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v10));
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSMutableURLRequest requestWithURL:cachePolicy:timeoutInterval:](
              &OBJC_CLASS___NSMutableURLRequest,
              "requestWithURL:cachePolicy:timeoutInterval:",
              v11,
              1,
              5.0));
    v13 = objc_retainAutoreleasedReturnValue(+[NSURLSession defaultUserAgent](&OBJC_CLASS___NSURLSession, "defaultUserAgent"));
    -[NSMutableURLRequest setValue:forHTTPHeaderField:](v12, "setValue:forHTTPHeaderField:", v13, CFSTR("User-Agent"));
    objc_release(v13);
    v14 = objc_retainAutoreleasedReturnValue(+[NSURLSession sharedSession](&OBJC_CLASS___NSURLSession, "sharedSession"));
    v17[0] = _NSConcreteStackBlock;
    v17[1] = 3254779904LL;
    v17[2] = sub_100132C70;
    v17[3] = &unk_10071BF70;
    v18 = objc_retain(v4);
    v15 = objc_retainAutoreleasedReturnValue(
            -[NSURLSession dataTaskWithRequest:completionHandler:](
              v14,
              "dataTaskWithRequest:completionHandler:",
              v12,
              v17));
    objc_release(v14);
    -[NSURLSessionDataTask resume](v15, "resume");
    objc_release(v15);
    objc_release(v18);
LABEL_7:
    objc_release(v12);
    goto LABEL_8;
  }
  if ( v4 )
  {
    v19 = NSLocalizedDescriptionKey;
    v20 = CFSTR("invalid control key URL");
    v16 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v20,
              &v19,
              1));
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("DLWTailscaleSocket"),
              1,
              v16));
    objc_release(v16);
    (*((void (__fastcall **)(id, _QWORD, _QWORD, NSMutableURLRequest *))v4 + 2))(v4, 0, 0, v12);
    goto LABEL_7;
  }
LABEL_8:
  objc_release(v11);
  objc_release(v10);
  objc_release(v7);
  objc_release(v4);
}
