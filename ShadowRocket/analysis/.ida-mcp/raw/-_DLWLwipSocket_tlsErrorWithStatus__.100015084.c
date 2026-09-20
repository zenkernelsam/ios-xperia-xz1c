// -[DLWLwipSocket tlsErrorWithStatus:] @ 0x100015084
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWLwipSocket tlsErrorWithStatus:](DLWLwipSocket *self, SEL a2, int a3)
{
  NSString *v3; // x20
  NSDictionary *v4; // x21
  NSError *v5; // x19
  _BYTE v7[8]; // [xsp+8h] [xbp-38h] BYREF
  NSString *v8; // [xsp+10h] [xbp-30h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("TLS error: %d"),
           *(_QWORD *)&a3,
           NSLocalizedDescriptionKey));
  v8 = v3;
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v8,
           v7,
           1));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("DLWLwipSocketErrorDomain"),
           10,
           v4));
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
