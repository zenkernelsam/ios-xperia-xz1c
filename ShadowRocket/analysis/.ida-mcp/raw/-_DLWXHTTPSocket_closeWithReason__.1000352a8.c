// -[DLWXHTTPSocket closeWithReason:] @ 0x1000352a8
void __cdecl -[DLWXHTTPSocket closeWithReason:](DLWXHTTPSocket *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x19
  DLWXHTTPSession *v6; // x20
  DLWMuxSessionDelegate *v7; // x21
  unsigned int v8; // w22
  NSDictionary *v9; // x24
  NSError *v10; // x22
  NSErrorUserInfoKey v11; // [xsp+8h] [xbp-48h] BYREF
  void *v12; // [xsp+10h] [xbp-40h] BYREF
  char v13; // [xsp+60h] [xbp+10h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithFormat:arguments:", v4, &v13);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v6, "delegate"));
  v8 = -[DLWXHTTPSocket closed](self, "closed");
  -[DLWXHTTPSocket cleanup](self, "cleanup");
  if ( v6 && !v8 && v7 )
  {
    v11 = NSLocalizedDescriptionKey;
    v12 = v5;
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             &v12,
             &v11,
             1));
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("GCDAsyncSocketErrorDomain"),
              8,
              v9));
    objc_release(v9);
    -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v7, "muxSessionDidDisconnect:withError:", v6, v10);
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
}
