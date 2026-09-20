// -[DLWLwipSocket lwipErrorWithErrno:] @ 0x100014f84
id __cdecl -[DLWLwipSocket lwipErrorWithErrno:](DLWLwipSocket *self, SEL a2, int a3)
{
  __int64 v3; // x20
  NSString *v4; // x0
  NSString *v5; // x21
  const __CFString *v6; // x8
  NSDictionary *v7; // x22
  NSError *v8; // x19
  NSErrorUserInfoKey v10; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v11; // [xsp+10h] [xbp-30h] BYREF

  v3 = a3;
  v10 = NSLocalizedDescriptionKey;
  v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", ""));
  v5 = v4;
  v6 = &stru_100735290;
  if ( v4 )
    v6 = (const __CFString *)v4;
  v11 = v6;
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v11,
           &v10,
           1));
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("DLWLwipSocketErrorDomain"),
           v3,
           v7));
  objc_release(v7);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
