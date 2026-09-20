// -[DLWLowSocket writeLocalPacket:] @ 0x1000269cc size=0x1fc
void __cdecl -[DLWLowSocket writeLocalPacket:](DLWLowSocket *self, SEL a2, id a3)
{
  id v4; // x19
  _DWORD *v5; // x21
  int v6; // w8
  unsigned int addr; // w9
  int v8; // w10
  DLWServer *v9; // x21
  DLWLwipRouteManager *v10; // x21
  unsigned __int64 v11; // x20
  NSData *v12; // x22
  GCDLRUCache *v13; // x24
  id v14; // x23
  _QWORD v15[4]; // [xsp+0h] [xbp-60h] BYREF
  id v16; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  if ( *((_BYTE *)v5 + 9) != 6
    || !-[DLWLowSocket shouldInputLocalTCPPacketToLwip:](self, "shouldInputLocalTCPPacketToLwip:", v4) )
  {
    v6 = v5[4];
    addr = self->local_ip.addr;
    if ( v6 != addr )
      v5[4] = self->local_ip.addr;
    v8 = *((unsigned __int8 *)v5 + 9);
    if ( v8 == 17 )
    {
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v5 + 3,
                4,
                0));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket route](self, "route"));
      v14 = objc_retainAutoreleasedReturnValue(-[GCDLRUCache objectForKey:](v13, "objectForKey:", v12));
      objc_release(v13);
      if ( v14 )
        objc_msgSend(v14, "getBytes:length:", v5 + 3, 4);
      objc_release(v14);
      objc_release(v12);
    }
    else if ( v8 == 6 && v6 != addr && !-[DLWLowSocket lwipRawSocketEnabled](self, "lwipRawSocketEnabled") )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      objc_release(v9);
      if ( v9 )
      {
        objc_initWeak(&location, self);
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
        v11 = -[DLWLowSocket serverHash](self, "serverHash");
        v15[0] = _NSConcreteStackBlock;
        v15[1] = 3254779904LL;
        v15[2] = sub_100026BEC;
        v15[3] = &unk_100719040;
        objc_copyWeak(&v16, &location);
        -[DLWLwipRouteManager handlePacket:serverHash:completion:](
          v10,
          "handlePacket:serverHash:completion:",
          v4,
          v11,
          v15);
        objc_release(v10);
        objc_destroyWeak(&v16);
        objc_destroyWeak(&location);
        goto LABEL_16;
      }
    }
    -[DLWLowSocket writeLocalPacket4:](self, "writeLocalPacket4:", v4);
    goto LABEL_16;
  }
  -[DLWLwipContext inputPacket:](self->_lwipContext, "inputPacket:", v4);
LABEL_16:
  objc_release(v4);
}