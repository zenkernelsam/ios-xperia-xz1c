// -[GCDAsyncUdpSocket errnoErrorWithReason:] @ 0x100224374
id __cdecl -[GCDAsyncUdpSocket errnoErrorWithReason:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  id v3; // x19
  int *v4; // x0
  NSString *v5; // x20
  NSDictionary *v6; // x0
  NSDictionary *v7; // x21
  NSError *v8; // x22
  __int64 v10; // [xsp+10h] [xbp-40h]
  __int64 v11; // [xsp+18h] [xbp-38h]

  v3 = objc_retain(a3);
  v4 = __error();
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", strerror(*v4)));
  if ( v3 )
    v6 = +[NSDictionary dictionaryWithObjectsAndKeys:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjectsAndKeys:",
           v5,
           NSLocalizedDescriptionKey,
           v3,
           NSLocalizedFailureReasonErrorKey,
           0);
  else
    v6 = +[NSDictionary dictionaryWithObjectsAndKeys:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjectsAndKeys:",
           v5,
           NSLocalizedDescriptionKey,
           0,
           v10,
           v11);
  v7 = objc_retainAutoreleasedReturnValue(v6);
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           NSPOSIXErrorDomain,
           *__error(),
           v7));
  objc_release(v7);
  objc_release(v5);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v8);
}
