// -[DLWWireguardSocket connect] @ 0x10002e1a0
void __cdecl -[DLWWireguardSocket connect](DLWWireguardSocket *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x21
  unsigned __int16 v5; // w0
  __int16 v6; // w8
  unsigned __int16 v7; // w28
  DLWServer *v8; // x21
  NSString *v9; // x22
  const char *v10; // x20
  DLWServer *v11; // x22
  NSString *v12; // x23
  const char *v13; // x21
  DLWServer *v14; // x23
  NSString *v15; // x24
  DLWServer *v16; // x25
  NSString *v17; // x26
  const char *v18; // x22
  DLWServer *v19; // x23
  NSString *v20; // x24
  DLWServer *v21; // x25
  NSString *v22; // x26
  NSUInteger v23; // x27
  NSMutableArray *v24; // x20
  const __CFString *v25; // x2
  wireguard_tunnel *v26; // x0
  __int64 v27; // x20
  DLWAmneziaWGObfuscator *awg; // x0
  _BOOL4 v29; // w0
  DLWServer *v30; // x20
  NSString *v31; // x21
  DLWServer *v32; // x20
  DLWServer *v33; // x21
  id v34; // x20
  DLWLogger *v35; // x21
  NSString *v36; // x22
  void *v37; // x23
  void *v38; // x24
  DLWServer *v39; // x22
  NSString *v40; // x23
  OS_dispatch_queue *v41; // x24
  DLWRelaySocket *v42; // x21
  _BOOL8 v43; // x21
  DLWRelaySocket *v44; // x22
  DLWRelaySocket *v45; // x21
  NSString *v46; // x22
  NSMutableArray *v47; // x20
  __int128 v48; // [xsp+68h] [xbp-98h] BYREF

  self->flags |= 2u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v3, "keepalive"));
  v5 = (unsigned __int16)-[NSString intValue](v4, "intValue");
  if ( v5 >= 0xAu )
    v6 = v5;
  else
    v6 = 10;
  if ( v5 )
    v7 = v6;
  else
    v7 = 30;
  objc_release(v4);
  objc_release(v3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer publicKey](v8, "publicKey"));
  v10 = -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
  objc_release(v9);
  objc_release(v8);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWServer privateKey](v11, "privateKey"));
  v13 = -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String");
  objc_release(v12);
  objc_release(v11);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v14, "password"));
  if ( -[NSString length](v15, "length") < 0x20 )
  {
    v18 = 0;
  }
  else
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v16, "password"));
    v18 = -[NSString UTF8String](objc_retainAutorelease(v17), "UTF8String");
    objc_release(v17);
    objc_release(v16);
  }
  objc_release(v15);
  objc_release(v14);
  if ( !v10 || !v13 )
    goto LABEL_15;
  v19 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v20 = objc_retainAutoreleasedReturnValue(-[DLWServer publicKey](v19, "publicKey"));
  if ( -[NSString length](v20, "length") <= 0x1F )
  {
    objc_release(v20);
    objc_release(v19);
    goto LABEL_15;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v22 = objc_retainAutoreleasedReturnValue(-[DLWServer privateKey](v21, "privateKey"));
  v23 = -[NSString length](v22, "length");
  objc_release(v22);
  objc_release(v21);
  objc_release(v20);
  objc_release(v19);
  if ( v23 <= 0x1F )
    goto LABEL_15;
  if ( !-[DLWWireguardSocket ensureTunnelBuffers](self, "ensureTunnelBuffers") )
  {
    v47 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
    -[NSMutableArray removeAllObjects](v47, "removeAllObjects");
    objc_release(v47);
    v25 = CFSTR("wireguard buffer allocation failed");
    goto LABEL_16;
  }
  v26 = (wireguard_tunnel *)new_tunnel((__int64)v13, (__int64)v10, (__int64)v18, v7, 0, 0, 0);
  self->tunnel = v26;
  if ( !v26 )
  {
LABEL_15:
    v24 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
    -[NSMutableArray removeAllObjects](v24, "removeAllObjects");
    objc_release(v24);
    v25 = CFSTR("invalid x25519 key");
LABEL_16:
    -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", v25);
    return;
  }
  v27 = (__int64)v26;
  awg = self->awg;
  if ( awg )
  {
    -[DLWAmneziaWGObfuscator magicHeaders](awg, "magicHeaders");
    tunnel_set_type_range_alias(v27);
    v29 = -[DLWAmneziaWGObfuscator getV3Config:](self->awg, "getV3Config:", &v48);
    self->awgV3 = v29;
    if ( v29 )
    {
      DWORD2(v48) = -[DLWLowSocket mtu](self, "mtu");
      tunnel_set_amneziawg_v3_config((__int64)self->tunnel);
    }
  }
  v30 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v31 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v30, "host"));
  -[DLWWireguardSocket setHost:](self, "setHost:", v31);
  objc_release(v31);
  objc_release(v30);
  v32 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  -[DLWWireguardSocket setPort:](self, "setPort:", -[DLWServer finalPort](v32, "finalPort"));
  objc_release(v32);
  v33 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v34 = objc_retainAutoreleasedReturnValue(-[DLWServer rawForward](v33, "rawForward"));
  objc_release(v33);
  if ( v34 )
  {
    if ( byte_100804E10 == 1 )
    {
      v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v36 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v34, "type"));
      v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v34, "localizedDescription"));
      -[DLWLogger log:format:](
        v35,
        "log:format:",
        3,
        CFSTR("wireguard <%@> proxy pass type => %@ server => %@"),
        v36,
        v37,
        v38);
      objc_release(v38);
      objc_release(v37);
      objc_release(v36);
      objc_release(v35);
    }
  }
  v39 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v40 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v39, "uuid"));
  v41 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v42 = objc_retainAutoreleasedReturnValue(
          +[DLWRelaySocket socketWithServer:socketId:delegate:queue:](
            &OBJC_CLASS___DLWRelaySocket,
            "socketWithServer:socketId:delegate:queue:",
            v34,
            v40,
            self,
            v41));
  -[DLWWireguardSocket setSocket:](self, "setSocket:", v42);
  objc_release(v42);
  objc_release(v41);
  objc_release(v40);
  objc_release(v39);
  v43 = -[DLWLowSocket dnsRelay](self, "dnsRelay");
  v44 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket socket](self, "socket"));
  -[DLWRelaySocket setDnsRelay:](v44, "setDnsRelay:", v43);
  objc_release(v44);
  v45 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket socket](self, "socket"));
  v46 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket host](self, "host"));
  -[DLWRelaySocket connectToHost:port:](v45, "connectToHost:port:", v46, -[DLWWireguardSocket port](self, "port"));
  objc_release(v46);
  objc_release(v45);
  objc_release(v34);
}
