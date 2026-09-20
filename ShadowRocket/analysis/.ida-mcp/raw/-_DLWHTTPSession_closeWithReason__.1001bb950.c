// -[DLWHTTPSession closeWithReason:] @ 0x1001bb950 size=0x144
void __cdecl -[DLWHTTPSession closeWithReason:](DLWHTTPSession *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x20
  NSDictionary *v6; // x23
  NSError *v7; // x21
  DLWMuxSessionDelegate *v8; // x22
  NSErrorUserInfoKey v9; // [xsp+8h] [xbp-48h] BYREF
  void *v10; // [xsp+10h] [xbp-40h] BYREF
  char v11; // [xsp+60h] [xbp+10h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithFormat:arguments:", v4, &v11);
  objc_release(v4);
  v9 = NSLocalizedDescriptionKey;
  v10 = v5;
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v10,
           &v9,
           1));
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("GCDAsyncSocketErrorDomain"),
           8,
           v6));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v8, "muxSessionDidDisconnect:withError:", self, v7);
  objc_release(v8);
  objc_release(v7);
  objc_release(v5);
}