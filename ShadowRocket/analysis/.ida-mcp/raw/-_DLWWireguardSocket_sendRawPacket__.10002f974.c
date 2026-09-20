// -[DLWWireguardSocket sendRawPacket:] @ 0x10002f974
void __cdecl -[DLWWireguardSocket sendRawPacket:](DLWWireguardSocket *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int flags; // w8
  NSMutableArray *v6; // x20
  wireguard_tunnel *tunnel; // x21
  int v8; // w0
  __int64 v9; // x1
  __int64 v10; // x21
  DLWLogger *v11; // x22
  NSString *v12; // x23
  DLWLogger *v13; // x22
  NSString *v14; // x23

  v4 = objc_retain(a3);
  flags = self->flags;
  if ( (flags & 4) == 0 )
  {
    if ( (flags & 2) == 0 )
    {
      -[DLWWireguardSocket connect](self, "connect");
      flags = self->flags;
    }
    if ( (flags & 1) != 0 )
    {
      tunnel = self->tunnel;
      if ( tunnel && self->writeBuffer )
      {
        v8 = wireguard_write(
               tunnel,
               objc_msgSend(objc_retainAutorelease(v4), "bytes"),
               objc_msgSend(v4, "length"),
               self->writeBuffer,
               2048);
        v10 = v9;
        if ( v8 )
        {
          if ( v8 == 2 )
          {
            if ( byte_100804E10 == 1 )
            {
              v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
              -[DLWLogger log:format:](
                v11,
                "log:format:",
                0,
                CFSTR("wireguard <%@> write error => %s"),
                v12,
                wireguard_strerror(v10));
              objc_release(v12);
              objc_release(v11);
            }
            -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", CFSTR("write error"));
          }
          else if ( v8 == 1 )
          {
            -[DLWWireguardSocket sendSocketBuffer:length:](self, "sendSocketBuffer:length:", self->writeBuffer, v9);
          }
        }
        else if ( byte_100804E10 == 1 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          -[DLWLogger log:format:](v13, "log:format:", 0, CFSTR("wireguard <%@> write done => %ld"), v14, v10);
          objc_release(v14);
          objc_release(v13);
        }
        -[DLWWireguardSocket scheduleNextTickPacket](self, "scheduleNextTickPacket");
      }
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
      -[NSMutableArray addObject:](v6, "addObject:", v4);
      objc_release(v6);
    }
  }
  objc_release(v4);
}
