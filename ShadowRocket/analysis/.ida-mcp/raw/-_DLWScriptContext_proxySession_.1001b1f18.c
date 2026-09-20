// -[DLWScriptContext proxySession] @ 0x1001b1f18 size=0x30c
NSURLSession *__cdecl -[DLWScriptContext proxySession](DLWScriptContext *self, SEL a2)
{
  NSURLSession *proxySession; // x0
  NSURLSessionConfiguration *v5; // x20
  void *v6; // x21
  id v7; // x21
  NSDictionary *v8; // x22
  id v9; // x21
  void *v10; // x23
  NSNumber *v11; // x21
  NSNumber *v12; // x22
  NSNumber *v13; // x24
  NSNumber *v14; // x23
  NSDictionary *v15; // x25
  NSOperationQueue *v16; // x22
  NSURLSession *v17; // x0
  NSURLSession *v18; // x8
  NSURLSession *v19; // x19
  _QWORD v20[6]; // [xsp+8h] [xbp-C8h] BYREF
  _QWORD v21[6]; // [xsp+38h] [xbp-98h] BYREF
  const __CFString *v22; // [xsp+68h] [xbp-68h] BYREF
  id v23; // [xsp+70h] [xbp-60h] BYREF

  proxySession = self->_proxySession;
  if ( proxySession )
    return objc_autoreleaseReturnValue(objc_retain(proxySession));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSURLSessionConfiguration defaultSessionConfiguration](
           &OBJC_CLASS___NSURLSessionConfiguration,
           "defaultSessionConfiguration"));
  -[NSURLSessionConfiguration setAllowsCellularAccess:](v5, "setAllowsCellularAccess:", 1);
  -[NSURLSessionConfiguration setHTTPShouldSetCookies:](v5, "setHTTPShouldSetCookies:", 1);
  -[NSURLSessionConfiguration setHTTPShouldUsePipelining:](v5, "setHTTPShouldUsePipelining:", 1);
  -[NSURLSessionConfiguration setRequestCachePolicy:](v5, "setRequestCachePolicy:", 4);
  -[NSURLSessionConfiguration setTimeoutIntervalForRequest:](v5, "setTimeoutIntervalForRequest:", 10.0);
  v6 = objc_msgSend(
         objc_alloc((Class)&OBJC_CLASS___NSURLCache),
         "initWithMemoryCapacity:diskCapacity:diskPath:",
         0,
         0,
         0);
  -[NSURLSessionConfiguration setURLCache:](v5, "setURLCache:", v6);
  objc_release(v6);
  v22 = CFSTR("User-Agent");
  v7 = objc_retainAutoreleasedReturnValue(+[NSURLSession defaultUserAgent](&OBJC_CLASS___NSURLSession, "defaultUserAgent"));
  v23 = v7;
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v23,
           &v22,
           1));
  -[NSURLSessionConfiguration setHTTPAdditionalHeaders:](v5, "setHTTPAdditionalHeaders:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v10 = objc_msgSend(v9, "proxyServerPort");
  objc_release(v9);
  v20[0] = CFSTR("HTTPEnable");
  v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v21[0] = v11;
  v21[1] = CFSTR("127.0.0.1");
  v20[1] = CFSTR("HTTPProxy");
  v20[2] = CFSTR("HTTPPort");
  v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", v10));
  v21[2] = v12;
  v20[3] = CFSTR("HTTPSEnable");
  v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v21[3] = v13;
  v21[4] = CFSTR("127.0.0.1");
  v20[4] = CFSTR("HTTPSProxy");
  v20[5] = CFSTR("HTTPSPort");
  v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", v10));
  v21[5] = v14;
  v15 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v21,
            v20,
            6));
  -[NSURLSessionConfiguration setConnectionProxyDictionary:](v5, "setConnectionProxyDictionary:", v15);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext operationQueue](self, "operationQueue"));
  v17 = objc_retainAutoreleasedReturnValue(
          +[NSURLSession sessionWithConfiguration:delegate:delegateQueue:](
            &OBJC_CLASS___NSURLSession,
            "sessionWithConfiguration:delegate:delegateQueue:",
            v5,
            0,
            v16));
  v18 = self->_proxySession;
  self->_proxySession = v17;
  objc_release(v18);
  objc_release(v16);
  v19 = objc_retain(self->_proxySession);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v19);
}