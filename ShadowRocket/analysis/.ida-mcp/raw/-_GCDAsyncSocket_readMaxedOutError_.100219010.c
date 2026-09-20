// -[GCDAsyncSocket readMaxedOutError] @ 0x100219010
id __cdecl -[GCDAsyncSocket readMaxedOutError](GCDAsyncSocket *self, SEL a2)
{
  NSDictionary *v2; // x19
  NSError *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           CFSTR("Read operation reached set maximum length"),
           NSLocalizedDescriptionKey));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncSocketErrorDomain"),
           6,
           v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
