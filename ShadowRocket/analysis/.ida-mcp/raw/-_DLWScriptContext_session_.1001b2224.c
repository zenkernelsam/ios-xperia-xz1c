// -[DLWScriptContext session] @ 0x1001b2224 size=0x1c4
NSURLSession *__cdecl -[DLWScriptContext session](DLWScriptContext *self, SEL a2)
{
  NSURLSession *session; // x0
  NSURLSessionConfiguration *v5; // x20
  void *v6; // x21
  id v7; // x21
  NSDictionary *v8; // x22
  NSOperationQueue *v9; // x22
  NSURLSession *v10; // x0
  NSURLSession *v11; // x8
  NSURLSession *v12; // x19
  const __CFString *v13; // [xsp+8h] [xbp-48h] BYREF
  id v14; // [xsp+10h] [xbp-40h] BYREF

  session = self->_session;
  if ( session )
    return objc_autoreleaseReturnValue(objc_retain(session));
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
  v13 = CFSTR("User-Agent");
  v7 = objc_retainAutoreleasedReturnValue(+[NSURLSession defaultUserAgent](&OBJC_CLASS___NSURLSession, "defaultUserAgent"));
  v14 = v7;
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v14,
           &v13,
           1));
  -[NSURLSessionConfiguration setHTTPAdditionalHeaders:](v5, "setHTTPAdditionalHeaders:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext operationQueue](self, "operationQueue"));
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSURLSession sessionWithConfiguration:delegate:delegateQueue:](
            &OBJC_CLASS___NSURLSession,
            "sessionWithConfiguration:delegate:delegateQueue:",
            v5,
            0,
            v9));
  v11 = self->_session;
  self->_session = v10;
  objc_release(v11);
  objc_release(v9);
  v12 = objc_retain(self->_session);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v12);
}