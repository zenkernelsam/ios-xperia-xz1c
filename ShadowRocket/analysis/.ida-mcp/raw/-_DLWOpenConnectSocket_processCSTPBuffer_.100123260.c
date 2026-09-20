// -[DLWOpenConnectSocket processCSTPBuffer] @ 0x100123260
void __cdecl -[DLWOpenConnectSocket processCSTPBuffer](DLWOpenConnectSocket *self, SEL a2)
{
  char *v3; // x20
  char *v4; // x23
  __int64 v5; // x22
  __int64 v6; // x28
  unsigned __int64 v7; // x27
  DLWLogger *v8; // x22
  NSString *v9; // x23
  DLWLogger *v10; // x20
  NSString *v11; // x21
  const __CFString *v12; // x2
  DLWLogger *v13; // x20
  NSString *v14; // x21

  if ( -[NSMutableData length](self->readBuffer, "length") < 8 )
  {
    v3 = 0;
LABEL_19:
    if ( v3 == (char *)-[NSMutableData length](self->readBuffer, "length") )
    {
      -[NSMutableData setLength:](self->readBuffer, "setLength:", 0);
    }
    else if ( v3 )
    {
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        self->readBuffer,
        "replaceBytesInRange:withBytes:length:",
        0,
        v3,
        0,
        0);
    }
  }
  else
  {
    v3 = 0;
    while ( 1 )
    {
      v4 = &v3[(_QWORD)-[NSMutableData bytes](self->readBuffer, "bytes")];
      if ( *v4 != 83 || v4[1] != 84 || v4[2] != 70 || v4[3] != 1 )
        break;
      v5 = __rev16(*((unsigned __int16 *)v4 + 2));
      v6 = (unsigned __int8)v4[6];
      v7 = (unsigned int)(v5 + 8);
      if ( (_BYTE *)-[NSMutableData length](self->readBuffer, "length") - v3 < v7 )
        goto LABEL_19;
      if ( (_DWORD)v6 )
      {
        if ( (_DWORD)v6 == 3 )
        {
          -[DLWOpenConnectSocket sendCSTPFrameWithType:payload:](self, "sendCSTPFrameWithType:payload:", 4, 0);
        }
        else
        {
          if ( (_DWORD)v6 == 5 )
          {
            v12 = CFSTR("received disconnect");
            goto LABEL_26;
          }
          if ( byte_100804E10 == 1 )
          {
            v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
            -[DLWLogger log:format:](v8, "log:format:", 1, CFSTR("openconnect <%@> unknown packet type %d"), v9, v6);
            objc_release(v9);
            objc_release(v8);
          }
        }
      }
      else
      {
        if ( !-[DLWOpenConnectSocket validateIPWithBytes:length:](self, "validateIPWithBytes:length:", v4 + 8, v5) )
        {
          if ( byte_100804E10 == 1 )
          {
            v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v13,
              "log:format:",
              0,
              CFSTR("openconnect <%@> invalid DATA packet size %d"),
              v14,
              v5);
            objc_release(v14);
            objc_release(v13);
          }
          v12 = CFSTR("invalid DATA packet size");
          goto LABEL_26;
        }
        -[DLWLowSocket handleIncomingIPPacketWithBytes:length:](
          self,
          "handleIncomingIPPacketWithBytes:length:",
          v4 + 8,
          v5);
      }
      v3 += v7;
      if ( (unsigned __int64)((_BYTE *)-[NSMutableData length](self->readBuffer, "length") - v3) <= 7 )
        goto LABEL_19;
    }
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v10, "log:format:", 0, CFSTR("openconnect <%@> invalid CSTP header"), v11);
      objc_release(v11);
      objc_release(v10);
    }
    v12 = CFSTR("invalid CSTP header");
LABEL_26:
    -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", v12);
  }
}
