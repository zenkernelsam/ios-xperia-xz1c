// -[GCDAsyncSocket otherError:] @ 0x1002191f0
id __cdecl -[GCDAsyncSocket otherError:](GCDAsyncSocket *self, SEL a2, id a3)
{
  NSDictionary *v3; // x19
  NSError *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           a3,
           NSLocalizedDescriptionKey));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncSocketErrorDomain"),
           8,
           v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
