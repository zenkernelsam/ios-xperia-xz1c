// -[GCDAsyncUdpSocket sendTimeoutError] @ 0x100224484
id __cdecl -[GCDAsyncUdpSocket sendTimeoutError](GCDAsyncUdpSocket *self, SEL a2)
{
  NSDictionary *v2; // x19
  NSError *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           CFSTR("Send operation timed out"),
           NSLocalizedDescriptionKey));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncUdpSocketErrorDomain"),
           3,
           v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
