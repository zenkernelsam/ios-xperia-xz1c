// -[GCDAsyncSocket errnoError] @ 0x1002165d4
id __cdecl -[GCDAsyncSocket errnoError](GCDAsyncSocket *self, SEL a2)
{
  int *v2; // x0
  NSString *v3; // x19
  NSDictionary *v4; // x20
  NSError *v5; // x21

  v2 = __error();
  v3 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", strerror(*v2)));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           v3,
           NSLocalizedDescriptionKey));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           NSPOSIXErrorDomain,
           *__error(),
           v4));
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
