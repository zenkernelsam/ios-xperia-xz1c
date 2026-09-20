// -[DLWLowSocket writeLocalPacket6:] @ 0x100026d38 size=0x248
void __cdecl -[DLWLowSocket writeLocalPacket6:](DLWLowSocket *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  bool v6; // zf
  int v7; // w8
  int v8; // w9
  DLWServer *v9; // x21
  DLWLwipRouteManager *v10; // x21
  unsigned __int64 v11; // x20
  NSData *v12; // x22
  GCDLRUCache *v13; // x23
  id v14; // x20
  DLWPacketTunnelProvider *v15; // x20
  _QWORD v16[4]; // [xsp+0h] [xbp-60h] BYREF
  id v17; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  if ( v5[6] == 6 && -[DLWLowSocket shouldInputLocalTCPPacketToLwip:](self, "shouldInputLocalTCPPacketToLwip:", v4) )
  {
    -[DLWLwipContext inputPacket:](self->_lwipContext, "inputPacket:", v4);
    goto LABEL_23;
  }
  v6 = *((_QWORD *)v5 + 3) == *(_QWORD *)self->local_ip6.addr
    && *((_QWORD *)v5 + 4) == *(_QWORD *)&self->local_ip6.addr[2];
  v7 = !v6;
  if ( !v6 )
    *(ip6_addr_packed *)(v5 + 24) = self->local_ip6;
  v8 = (unsigned __int8)v5[6];
  if ( v8 == 17 )
  {
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v5 + 8,
              16,
              0));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket route](self, "route"));
    v14 = objc_retainAutoreleasedReturnValue(-[GCDLRUCache objectForKey:](v13, "objectForKey:", v12));
    objc_release(v13);
    if ( v14 )
      objc_msgSend(v14, "getBytes:length:", v5 + 8, 16);
    *((_WORD *)v5 + 23) = 0;
    *((_WORD *)v5 + 23) = sub_100021188(v5);
    objc_release(v14);
    objc_release(v12);
    goto LABEL_21;
  }
  if ( v8 != 6 )
  {
LABEL_21:
    v15 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
    -[DLWPacketTunnelProvider writePacket:](v15, "writePacket:", v4);
    objc_release(v15);
    goto LABEL_23;
  }
  if ( v7
    && !-[DLWLowSocket lwipRawSocketEnabled](self, "lwipRawSocketEnabled")
    && (v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server")), objc_release(v9), v9) )
  {
    objc_initWeak(&location, self);
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
    v11 = -[DLWLowSocket serverHash](self, "serverHash");
    v16[0] = _NSConcreteStackBlock;
    v16[1] = 3254779904LL;
    v16[2] = sub_100026FA4;
    v16[3] = &unk_100719040;
    objc_copyWeak(&v17, &location);
    -[DLWLwipRouteManager handlePacket:serverHash:completion:](v10, "handlePacket:serverHash:completion:", v4, v11, v16);
    objc_release(v10);
    objc_destroyWeak(&v17);
    objc_destroyWeak(&location);
  }
  else
  {
    -[DLWLowSocket writeLocalTCPPacket6:](self, "writeLocalTCPPacket6:", v4);
  }
LABEL_23:
  objc_release(v4);
}