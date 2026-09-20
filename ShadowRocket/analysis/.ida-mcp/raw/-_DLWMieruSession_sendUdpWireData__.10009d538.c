// -[DLWMieruSession sendUdpWireData:] @ 0x10009d538 size=0x18c
bool __cdecl -[DLWMieruSession sendUdpWireData:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDispatchUDPSocket *v5; // x21
  unsigned int v6; // w22
  DLWDispatchUDPSocket *v7; // x21
  signed __int64 v8; // x22
  void *v9; // x0
  bool v10; // w21
  NSString *v11; // x0
  DLWDispatchUDPSocket *v12; // x22
  int *v14; // x0
  __int64 v15; // [xsp+8h] [xbp-48h]
  _QWORD v16[2]; // [xsp+10h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length")
    && (v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket")),
        v6 = -[DLWDispatchUDPSocket isConnected](v5, "isConnected"),
        objc_release(v5),
        v6) )
  {
    v16[0] = objc_msgSend(objc_retainAutorelease(v4), "bytes");
    v16[1] = objc_msgSend(v4, "length");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
    v8 = -[DLWDispatchUDPSocket sendVecs:length:](v7, "sendVecs:length:", v16, 1);
    objc_release(v7);
    v9 = objc_msgSend(v4, "length");
    v10 = v8 == (_QWORD)v9;
    if ( (void *)v8 != v9 )
    {
      if ( v8 < 0 )
      {
        if ( *__error() == 35 || *__error() == 35 )
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
          -[DLWDispatchUDPSocket resumeWriteSource](v12, "resumeWriteSource");
          goto LABEL_12;
        }
        v14 = __error();
        v11 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("mieru udp send error => %s"),
                strerror(*v14),
                v15);
      }
      else
      {
        v11 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("mieru udp partial send => %zd/%lu"),
                v8,
                objc_msgSend(v4, "length"));
      }
      v12 = objc_retainAutoreleasedReturnValue(v11);
      -[DLWMieruSession closeWithReason:](self, "closeWithReason:", v12);
LABEL_12:
      objc_release(v12);
    }
  }
  else
  {
    v10 = 0;
  }
  objc_release(v4);
  return v10;
}