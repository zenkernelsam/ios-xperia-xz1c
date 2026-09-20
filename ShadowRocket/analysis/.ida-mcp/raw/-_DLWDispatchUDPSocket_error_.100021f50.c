// -[DLWDispatchUDPSocket error] @ 0x100021f50 size=0xc0
id __cdecl -[DLWDispatchUDPSocket error](DLWDispatchUDPSocket *self, SEL a2)
{
  NSString *v3; // x20
  NSDictionary *v4; // x21
  NSError *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", strerror(self->socketError)));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjectsAndKeys:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjectsAndKeys:",
           v3,
           NSLocalizedDescriptionKey,
           0));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           NSPOSIXErrorDomain,
           self->socketError,
           v4));
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}