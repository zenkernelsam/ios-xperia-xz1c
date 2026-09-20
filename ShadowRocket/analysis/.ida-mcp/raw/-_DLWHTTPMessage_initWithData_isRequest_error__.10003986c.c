// -[DLWHTTPMessage initWithData:isRequest:error:] @ 0x10003986c
// local variable allocation has failed, the output may be wrong!
DLWHTTPMessage *__cdecl -[DLWHTTPMessage initWithData:isRequest:error:](
        DLWHTTPMessage *self,
        SEL a2,
        id a3,
        bool a4,
        id *a5)
{
  _BOOL8 v6; // x20
  id v8; // x19
  char *v9; // x20
  NSDictionary *v10; // x23
  NSErrorUserInfoKey v12; // [xsp+8h] [xbp-48h] BYREF
  const __CFString *v13; // [xsp+10h] [xbp-40h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = -[DLWHTTPMessage initEmptyWithIsRequest:](self, "initEmptyWithIsRequest:", v6);
  if ( v9
    && (unsigned int)llhttp_execute(
                       v9 + 104,
                       objc_msgSend(objc_retainAutorelease(v8), "bytes"),
                       objc_msgSend(v8, "length")) )
  {
    if ( a5 )
    {
      v12 = NSLocalizedDescriptionKey;
      v13 = CFSTR("Incomplete HTTP message.");
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                &v13,
                &v12,
                1));
      *a5 = objc_autorelease(
              objc_retainAutoreleasedReturnValue(
                +[NSError errorWithDomain:code:userInfo:](
                  &OBJC_CLASS___NSError,
                  "errorWithDomain:code:userInfo:",
                  CFSTR("DLWHTTPMessageErrorDomain"),
                  0,
                  v10)));
      objc_release(v10);
      a5 = 0;
    }
  }
  else
  {
    a5 = objc_retain(v9);
  }
  objc_release(v8);
  objc_release(v9);
  return (DLWHTTPMessage *)a5;
}
