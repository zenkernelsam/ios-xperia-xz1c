// -[DLWTcpSocket tun_closeWithReason:] @ 0x10015e4fc
void __cdecl -[DLWTcpSocket tun_closeWithReason:](DLWTcpSocket *self, SEL a2, id a3)
{
  id v4; // x21
  NSDictionary *v5; // x20
  NSError *v6; // x22
  NSErrorUserInfoKey v7; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+10h] [xbp-30h] BYREF

  if ( (self->nw_flags & 1) != 0 )
  {
    v7 = NSLocalizedDescriptionKey;
    v8 = a3;
    v4 = objc_retain(a3);
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             &v8,
             &v7,
             1));
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSError errorWithDomain:code:userInfo:](
             &OBJC_CLASS___NSError,
             "errorWithDomain:code:userInfo:",
             CFSTR("GCDAsyncSocketErrorDomain"),
             7,
             v5));
    objc_release(v4);
    -[DLWTcpSocket tun_closeWithError:](self, "tun_closeWithError:", v6);
    objc_release(v6);
    objc_release(v5);
  }
}
