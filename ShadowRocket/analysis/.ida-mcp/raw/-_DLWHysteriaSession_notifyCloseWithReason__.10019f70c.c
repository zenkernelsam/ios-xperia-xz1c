// -[DLWHysteriaSession notifyCloseWithReason:] @ 0x10019f70c size=0x138
void __cdecl -[DLWHysteriaSession notifyCloseWithReason:](DLWHysteriaSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMuxSessionDelegate *v5; // x21
  unsigned int flags; // w9
  NSDictionary *v7; // x23
  NSError *v8; // x22
  NSErrorUserInfoKey v9; // [xsp+8h] [xbp-48h] BYREF
  id v10; // [xsp+10h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  if ( v5 )
  {
    flags = self->flags;
    if ( (flags & 0x80) == 0 )
    {
      self->flags = flags | 0x80;
      if ( v4 )
      {
        v9 = NSLocalizedDescriptionKey;
        v10 = v4;
        v7 = objc_retainAutoreleasedReturnValue(
               +[NSDictionary dictionaryWithObjects:forKeys:count:](
                 &OBJC_CLASS___NSDictionary,
                 "dictionaryWithObjects:forKeys:count:",
                 &v10,
                 &v9,
                 1));
        v8 = objc_retainAutoreleasedReturnValue(
               +[NSError errorWithDomain:code:userInfo:](
                 &OBJC_CLASS___NSError,
                 "errorWithDomain:code:userInfo:",
                 CFSTR("DLWHysteriaSessionError"),
                 1,
                 v7));
        objc_release(v7);
      }
      else
      {
        v8 = 0;
      }
      -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v5, "muxSessionDidDisconnect:withError:", self, v8);
      objc_release(v8);
    }
  }
  objc_release(v5);
  objc_release(v4);
}