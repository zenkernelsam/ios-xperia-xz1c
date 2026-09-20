// -[DLWMasqueSocket closeWithReason:] @ 0x100031b38
void __cdecl -[DLWMasqueSocket closeWithReason:](DLWMasqueSocket *self, SEL a2, id a3)
{
  __CFString *v4; // x20
  DLWLogger *v5; // x21
  NSString *v6; // x0
  NSString *v7; // x22
  const __CFString *v8; // x8

  v4 = (__CFString *)objc_retain(a3);
  if ( (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)4
    && ((id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3
     || self->_session
     || self->_relaySocket
     || self->_tickTimer) )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      v7 = v6;
      v8 = CFSTR("unknown");
      if ( v4 )
        v8 = v4;
      -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("masque <%@> close => %@"), v6, v8);
      objc_release(v7);
      objc_release(v5);
    }
    -[DLWLowSocket resetPendingPackets](self, "resetPendingPackets");
    -[DLWMasqueSocket cleanupSession](self, "cleanupSession");
  }
  objc_release(v4);
}
