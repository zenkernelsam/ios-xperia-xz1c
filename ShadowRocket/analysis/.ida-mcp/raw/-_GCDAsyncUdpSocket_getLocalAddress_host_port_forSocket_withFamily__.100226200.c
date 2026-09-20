// -[GCDAsyncUdpSocket getLocalAddress:host:port:forSocket:withFamily:] @ 0x100226200
bool __cdecl -[GCDAsyncUdpSocket getLocalAddress:host:port:forSocket:withFamily:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id *a3,
        id *a4,
        unsigned __int16 *a5,
        int a6,
        int a7)
{
  NSData *v11; // x22
  void *v12; // x24
  unsigned __int16 v13; // w0
  unsigned __int16 v14; // w23
  NSData *v15; // x0
  id v16; // x0
  socklen_t v18; // [xsp+8h] [xbp-58h] BYREF
  sockaddr v19; // [xsp+Ch] [xbp-54h] BYREF

  if ( a7 != 30 )
  {
    if ( a7 == 2 )
    {
      v18 = 16;
      if ( !getsockname(a6, &v19, &v18) )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v19, v18));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "hostFromSockaddr4:", &v19));
        v13 = (unsigned __int16)objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "portFromSockaddr4:", &v19);
        goto LABEL_14;
      }
    }
LABEL_6:
    v11 = 0;
    v12 = 0;
    v14 = 0;
    if ( !a3 )
      goto LABEL_8;
    goto LABEL_7;
  }
  v18 = 28;
  if ( getsockname(a6, &v19, &v18) )
    goto LABEL_6;
  v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v19, v18));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "hostFromSockaddr6:", &v19));
  v13 = (unsigned __int16)objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "portFromSockaddr6:", &v19);
LABEL_14:
  v14 = v13;
  if ( a3 )
  {
LABEL_7:
    v15 = objc_retainAutorelease(v11);
    *a3 = v11;
  }
LABEL_8:
  if ( a4 )
  {
    v16 = objc_retainAutorelease(v12);
    *a4 = v12;
  }
  if ( a5 )
    *a5 = v14;
  objc_release(v12);
  objc_release(v11);
  return v11 != 0;
}
