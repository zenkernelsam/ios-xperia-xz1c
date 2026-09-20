// -[DLWMkcpConnection gaiError:] @ 0x10044cda0
id __cdecl -[DLWMkcpConnection gaiError:](DLWMkcpConnection *self, SEL a2, int a3)
{
  NSString *v4; // x20
  NSDictionary *v5; // x21
  NSError *v6; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithCString:encoding:](
           &OBJC_CLASS___NSString,
           "stringWithCString:encoding:",
           gai_strerror(a3),
           1));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           v4,
           NSLocalizedDescriptionKey));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("kCFStreamErrorDomainNetDB"),
           a3,
           v5));
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
