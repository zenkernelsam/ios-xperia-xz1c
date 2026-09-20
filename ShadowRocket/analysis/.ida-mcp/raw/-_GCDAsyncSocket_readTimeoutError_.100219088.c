// -[GCDAsyncSocket readTimeoutError] @ 0x100219088
id __cdecl -[GCDAsyncSocket readTimeoutError](GCDAsyncSocket *self, SEL a2)
{
  NSDictionary *v2; // x19
  NSError *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           CFSTR("Read operation timed out"),
           NSLocalizedDescriptionKey));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncSocketErrorDomain"),
           4,
           v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
