// -[DLWMkcpConnection doConnectTimeout] @ 0x10044ca2c
void __cdecl -[DLWMkcpConnection doConnectTimeout](DLWMkcpConnection *self, SEL a2)
{
  NSDictionary *v3; // x20
  NSError *v4; // x21
  NSErrorUserInfoKey v5; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v6; // [xsp+10h] [xbp-30h] BYREF

  -[DLWMkcpConnection endConnectTimeout](self, "endConnectTimeout");
  v5 = NSLocalizedDescriptionKey;
  v6 = CFSTR("mkcp connect timeout error");
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v6,
           &v5,
           1));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("DLWMkcpErrorDomain"),
           -5,
           v3));
  -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v4);
  objc_release(v4);
  objc_release(v3);
}
