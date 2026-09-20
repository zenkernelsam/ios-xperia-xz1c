// -[DLWMuxSocket connectionClosedError] @ 0x10004ee6c
id __cdecl -[DLWMuxSocket connectionClosedError](DLWMuxSocket *self, SEL a2)
{
  NSDictionary *v2; // x21
  NSError *v3; // x19
  NSErrorUserInfoKey v5; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v6; // [xsp+10h] [xbp-30h] BYREF

  v5 = NSLocalizedDescriptionKey;
  v6 = CFSTR("Socket closed by remote peer");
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
           7,
           v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
