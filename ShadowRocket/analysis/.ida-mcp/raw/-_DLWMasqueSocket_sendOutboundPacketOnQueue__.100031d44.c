// -[DLWMasqueSocket sendOutboundPacketOnQueue:] @ 0x100031d44
void __cdecl -[DLWMasqueSocket sendOutboundPacketOnQueue:](DLWMasqueSocket *self, SEL a2, id a3)
{
  id v4; // x19
  masque_session *session; // x21
  void *v6; // x22
  void *v7; // x23
  __int64 v8; // x0
  __int64 v9; // x0
  bool v10; // zf
  NSMutableArray *v11; // x20
  __int64 v12; // x21
  DLWLogger *v13; // x22
  NSString *v14; // x23

  v4 = objc_retain(a3);
  if ( (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3
    && (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)4 )
  {
    if ( self->_session && (id)-[DLWMasqueSocket sessionState](self, "sessionState") == (id)2 )
    {
      session = self->_session;
      v6 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
      v7 = objc_msgSend(v4, "length");
      v8 = masque_now_ns(v7);
      v9 = masque_session_send_ip((__int64)session, v6, (size_t)v7, v8);
      v10 = (_DWORD)v9 == -9 || (_DWORD)v9 == 0;
      if ( !v10 && byte_100804E10 == 1 )
      {
        v12 = v9;
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v13,
          "log:format:",
          1,
          CFSTR("masque <%@> send packet failed length => %lu error => %s"),
          v14,
          objc_msgSend(v4, "length"),
          masque_result_string(v12));
        objc_release(v14);
        objc_release(v13);
      }
      -[DLWMasqueSocket driveSessionOnQueue](self, "driveSessionOnQueue");
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
      -[NSMutableArray addObject:](v11, "addObject:", v4);
      objc_release(v11);
    }
  }
  objc_release(v4);
}
