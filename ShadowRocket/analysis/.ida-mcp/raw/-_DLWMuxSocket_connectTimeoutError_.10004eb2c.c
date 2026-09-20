// -[DLWMuxSocket connectTimeoutError] @ 0x10004eb2c
id __cdecl -[DLWMuxSocket connectTimeoutError](DLWMuxSocket *self, SEL a2)
{
  NSDictionary *v2; // x21
  NSError *v3; // x19
  NSErrorUserInfoKey v5; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v6; // [xsp+10h] [xbp-30h] BYREF

  v5 = NSLocalizedDescriptionKey;
  v6 = CFSTR("Attempt to connect to host timed out");
  v2 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v6,
           &v5,
           1));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncSocketErrorDomain"),
           3,
           v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
