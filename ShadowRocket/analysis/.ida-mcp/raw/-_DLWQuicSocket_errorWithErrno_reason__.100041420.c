// -[DLWQuicSocket errorWithErrno:reason:] @ 0x100041420
id __cdecl -[DLWQuicSocket errorWithErrno:reason:](DLWQuicSocket *self, SEL a2, int a3, id a4)
{
  id v5; // x21
  NSString *v6; // x20
  NSDictionary *v7; // x22
  NSError *v8; // x19
  _QWORD v10[2]; // [xsp+8h] [xbp-48h] BYREF
  _QWORD v11[2]; // [xsp+18h] [xbp-38h] BYREF

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", strerror(a3)));
  v10[0] = NSLocalizedDescriptionKey;
  v10[1] = NSLocalizedFailureReasonErrorKey;
  v11[0] = v6;
  v11[1] = v5;
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           v11,
           v10,
           2));
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           NSPOSIXErrorDomain,
           a3,
           v7));
  objc_release(v5);
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}
