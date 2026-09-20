// -[DLWV2raySession closeWithReason:] @ 0x100140de0 size=0xbc
void __cdecl -[DLWV2raySession closeWithReason:](DLWV2raySession *self, SEL a2, id a3)
{
  id v4; // x21
  DLWLogger *v5; // x20
  NSString *v6; // x22

  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retain(a3);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("v2ray session <%@> close reason => %@"), v6, v4);
    objc_release(v4);
    objc_release(v6);
    objc_release(v5);
  }
  -[DLWMuxSession setCloseWait:](self, "setCloseWait:", 0);
  -[DLWV2raySession requestSessionClose](self, "requestSessionClose");
}