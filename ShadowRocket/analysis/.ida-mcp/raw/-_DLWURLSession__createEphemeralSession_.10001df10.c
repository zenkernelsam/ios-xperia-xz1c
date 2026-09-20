// -[DLWURLSession _createEphemeralSession] @ 0x10001df10 size=0x13c
id __cdecl -[DLWURLSession _createEphemeralSession](DLWURLSession *self, SEL a2)
{
  NSURLSessionConfiguration *v2; // x19
  id v3; // x20
  NSDictionary *v4; // x21
  NSArray *v5; // x20
  NSURLSession *v6; // x20
  __int64 v8; // [xsp+0h] [xbp-40h] BYREF
  const __CFString *v9; // [xsp+8h] [xbp-38h] BYREF
  id v10; // [xsp+10h] [xbp-30h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(
         +[NSURLSessionConfiguration ephemeralSessionConfiguration](
           &OBJC_CLASS___NSURLSessionConfiguration,
           "ephemeralSessionConfiguration"));
  v9 = CFSTR("User-Agent");
  v3 = objc_retainAutoreleasedReturnValue(+[NSURLSession defaultUserAgent](&OBJC_CLASS___NSURLSession, "defaultUserAgent"));
  v10 = v3;
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v10,
           &v9,
           1));
  -[NSURLSessionConfiguration setHTTPAdditionalHeaders:](v2, "setHTTPAdditionalHeaders:", v4);
  objc_release(v4);
  objc_release(v3);
  v8 = objc_opt_class(&OBJC_CLASS___DLWURLProtocol);
  v5 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v8, 1));
  -[NSURLSessionConfiguration setProtocolClasses:](v2, "setProtocolClasses:", v5);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(+[NSURLSession sessionWithConfiguration:](&OBJC_CLASS___NSURLSession, "sessionWithConfiguration:", v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v6);
}