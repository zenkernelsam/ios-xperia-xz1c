// -[GCDAsyncUdpSocket maybeConnect] @ 0x100229050
void __cdecl -[GCDAsyncUdpSocket maybeConnect](GCDAsyncUdpSocket *self, SEL a2)
{
  GCDAsyncUdpSendPacket *v3; // x0
  GCDAsyncUdpSendPacket *v4; // x20
  int v5; // w22
  id v6; // x23
  id v7; // x21
  id v8; // x0
  void *v9; // x24
  unsigned __int8 v10; // w26
  id v11; // x25
  NSString *v12; // x0
  NSString *cachedConnectedHost; // x8
  unsigned int v14; // w26
  id v15; // [xsp+0h] [xbp-60h] BYREF
  id v16; // [xsp+8h] [xbp-58h] BYREF
  id v17; // [xsp+10h] [xbp-50h] BYREF
  id v18; // [xsp+18h] [xbp-48h] BYREF

  if ( (unsigned int)-[GCDAsyncUdpSendPacket isKindOfClass:](
                       self->currentSend,
                       "isKindOfClass:",
                       +[GCDAsyncUdpSpecialPacket class](&OBJC_CLASS___GCDAsyncUdpSpecialPacket, "class")) )
  {
    v3 = objc_retain(self->currentSend);
    v4 = v3;
    if ( ((__int64)v3->buffer & 1) != 0 )
    {
LABEL_13:
      objc_release(v4);
      return;
    }
    if ( v3->tag )
    {
      -[GCDAsyncUdpSocket notifyDidNotConnect:](self, "notifyDidNotConnect:");
LABEL_12:
      self->flags &= ~4u;
      -[GCDAsyncUdpSocket endCurrentSend](self, "endCurrentSend");
      -[GCDAsyncUdpSocket maybeDequeueSend](self, "maybeDequeueSend");
      goto LABEL_13;
    }
    v17 = 0;
    v18 = 0;
    v5 = -[GCDAsyncUdpSocket getAddress:error:fromAddresses:](
           self,
           "getAddress:error:fromAddresses:",
           &v18,
           &v17,
           *(_QWORD *)&v3->timeout);
    v6 = v18;
    v7 = objc_retain(v18);
    v8 = objc_retain(v17);
    v9 = v8;
    if ( v5 == 2 )
    {
      v16 = v8;
      v14 = -[GCDAsyncUdpSocket connectWithAddress4:error:](self, "connectWithAddress4:error:", v7, &v16);
      v11 = objc_retain(v16);
      objc_release(v9);
      v9 = v11;
      if ( v14 )
      {
LABEL_8:
        self->flags |= 0xAu;
        objc_storeStrong((id *)&self->cachedConnectedAddress, v6);
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "hostFromAddress:", v7));
        cachedConnectedHost = self->cachedConnectedHost;
        self->cachedConnectedHost = v12;
        objc_release(cachedConnectedHost);
        self->cachedConnectedPort = (unsigned __int16)objc_msgSend(
                                                        -[GCDAsyncUdpSocket class](self, "class"),
                                                        "portFromAddress:",
                                                        v7);
        self->cachedConnectedFamily = v5;
        -[GCDAsyncUdpSocket notifyDidConnectToAddress:](self, "notifyDidConnectToAddress:", v7);
        v9 = v11;
LABEL_11:
        objc_release(v9);
        objc_release(v7);
        goto LABEL_12;
      }
    }
    else if ( v5 == 30 )
    {
      v15 = v8;
      v10 = -[GCDAsyncUdpSocket connectWithAddress6:error:](self, "connectWithAddress6:error:", v7, &v15);
      v11 = objc_retain(v15);
      objc_release(v9);
      v9 = v11;
      if ( (v10 & 1) != 0 )
        goto LABEL_8;
    }
    -[GCDAsyncUdpSocket notifyDidNotConnect:](self, "notifyDidNotConnect:", v9);
    goto LABEL_11;
  }
}
