// -[DLWTunnelControlChannel errorWithCode:description:] @ 0x1001dcc2c size=0xec
id __cdecl -[DLWTunnelControlChannel errorWithCode:description:](
        DLWTunnelControlChannel *self,
        SEL a2,
        signed __int64 a3,
        id a4)
{
  const __CFString *v5; // x8
  id v6; // x22
  NSDictionary *v7; // x21
  NSError *v8; // x19
  NSErrorUserInfoKey v10; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v11; // [xsp+10h] [xbp-30h] BYREF

  if ( a4 )
    v5 = (const __CFString *)a4;
  else
    v5 = CFSTR("Tunnel control error");
  v10 = NSLocalizedDescriptionKey;
  v11 = v5;
  v6 = objc_retain(a4);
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
           CFSTR("DLWTunnelControlChannelErrorDomain"),
           a3,
           v7));
  objc_release(v6);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}