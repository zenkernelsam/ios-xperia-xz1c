// -[DLWOpenConnectSocket closeWithReason:] @ 0x10011fd5c
void __cdecl -[DLWOpenConnectSocket closeWithReason:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22

  v4 = objc_retain(a3);
  if ( -[DLWOpenConnectSocket sessionState](self, "sessionState") != 6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("openconnect <%@> close reason => %@"), v6, v4);
      objc_release(v6);
      objc_release(v5);
    }
    -[DLWOpenConnectSocket cleanup](self, "cleanup");
    -[DLWLowSocket resetPendingPackets](self, "resetPendingPackets");
    -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 0);
  }
  objc_release(v4);
}
