// -[DLWMkcpConnection errorWithErrno:reason:] @ 0x10044e568
id __cdecl -[DLWMkcpConnection errorWithErrno:reason:](DLWMkcpConnection *self, SEL a2, int a3, id a4)
{
  id v5; // x21
  NSString *v6; // x20
  NSDictionary *v7; // x22
  NSError *v8; // x19

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", strerror(a3)));
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjectsAndKeys:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjectsAndKeys:",
           v6,
           NSLocalizedDescriptionKey,
           v5,
           NSLocalizedFailureReasonErrorKey,
           0));
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           NSPOSIXErrorDomain,
           a3,
           v7));
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}
