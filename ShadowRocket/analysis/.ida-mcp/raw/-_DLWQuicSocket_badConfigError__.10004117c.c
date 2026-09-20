// -[DLWQuicSocket badConfigError:] @ 0x10004117c
id __cdecl -[DLWQuicSocket badConfigError:](DLWQuicSocket *self, SEL a2, id a3)
{
  id v3; // x20
  NSDictionary *v4; // x21
  NSError *v5; // x19
  NSErrorUserInfoKey v7; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+10h] [xbp-30h] BYREF

  v7 = NSLocalizedDescriptionKey;
  v8 = a3;
  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v8,
           &v7,
           1));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncSocketErrorDomain"),
           1,
           v4));
  objc_release(v3);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
