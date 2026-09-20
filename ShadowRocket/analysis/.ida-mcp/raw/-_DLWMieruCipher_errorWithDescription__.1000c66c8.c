// -[DLWMieruCipher errorWithDescription:] @ 0x1000c66c8
id __cdecl -[DLWMieruCipher errorWithDescription:](DLWMieruCipher *self, SEL a2, id a3)
{
  const __CFString *v3; // x8
  id v4; // x21
  NSDictionary *v5; // x20
  NSError *v6; // x19
  NSErrorUserInfoKey v8; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v9; // [xsp+10h] [xbp-30h] BYREF

  if ( a3 )
    v3 = (const __CFString *)a3;
  else
    v3 = CFSTR("mieru cipher error");
  v8 = NSLocalizedDescriptionKey;
  v9 = v3;
  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v9,
           &v8,
           1));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("DLWMieruCipherErrorDomain"),
           1,
           v5));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
