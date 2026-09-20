// -[DLWAnyTLSSession closeWithReason:] @ 0x100048f9c size=0x108
void __cdecl -[DLWAnyTLSSession closeWithReason:](DLWAnyTLSSession *self, SEL a2, id a3)
{
  id v4; // x22
  NSDictionary *v5; // x21
  NSError *v6; // x20
  DLWMuxSessionDelegate *v7; // x21
  NSErrorUserInfoKey v8; // [xsp+8h] [xbp-38h] BYREF
  id v9; // [xsp+10h] [xbp-30h] BYREF

  v8 = NSLocalizedDescriptionKey;
  v9 = a3;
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
           CFSTR("DLWAnyTLSSessionError"),
           -1,
           v5));
  objc_release(v4);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v7, "muxSessionDidDisconnect:withError:", self, v6);
  objc_release(v7);
  objc_release(v6);
}