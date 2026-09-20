// -[DLWTUICSession closeWithReason:] @ 0x100098fe4 size=0xe8
void __cdecl -[DLWTUICSession closeWithReason:](DLWTUICSession *self, SEL a2, id a3)
{
  id v4; // x20
  DLWLogger *v5; // x21
  NSString *v6; // x22
  DLWMuxSessionDelegate *v7; // x21

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tuic session <%@> close reason => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  objc_release(v7);
  if ( v7 )
    -[DLWTUICSession notifyCloseWithReason:](self, "notifyCloseWithReason:", v4);
  self->flags |= 0x2000u;
  -[DLWTUICSession cleanup](self, "cleanup");
  objc_release(v4);
}