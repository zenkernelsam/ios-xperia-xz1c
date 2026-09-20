// +[DLWRelaySocket socketWithServer:socketId:transport:delegate:queue:] @ 0x1000b207c size=0x238
DLWRelaySocket *__cdecl +[DLWRelaySocket socketWithServer:socketId:transport:delegate:queue:](
        id a1,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5,
        id a6,
        id a7)
{
  id v11; // x19
  id v12; // x20
  id v13; // x21
  id v14; // x22
  __objc2_class *v15; // x0
  void *v16; // x23
  unsigned int v17; // w24
  void *v18; // x23
  unsigned int v19; // w24
  void *v20; // x23
  void *v21; // x23
  unsigned int v22; // w24
  unsigned __int8 v23; // w24
  void *v24; // x23
  unsigned int v25; // w24
  DLWUdpRelaySocket *v26; // x0
  DLWUdpRelaySocket *v27; // x23

  v11 = objc_retain(a3);
  v12 = objc_retain(a4);
  v13 = objc_retain(a6);
  v14 = objc_retain(a7);
  if ( a5 != 1 )
  {
    if ( v11 )
    {
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
      v17 = (unsigned int)objc_msgSend(v16, "hasPrefix:", CFSTR("Shadowsocks"));
      objc_release(v16);
      if ( v17 )
      {
        if ( (unsigned int)objc_msgSend(v11, "uot") || (unsigned int)objc_msgSend(v11, "hasUdpOverTcp") )
          goto LABEL_17;
LABEL_14:
        v15 = &OBJC_CLASS___DLWUdpRelaySocket;
        goto LABEL_18;
      }
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
      v19 = (unsigned int)objc_msgSend(v18, "isEqualToString:", CFSTR("Brook"));
      objc_release(v18);
      if ( v19 )
      {
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "obfs"));
        if ( ((unsigned int)objc_msgSend(v20, "hasPrefix:", CFSTR("ws")) & 1) != 0 )
        {
          objc_release(v20);
        }
        else
        {
          v23 = (unsigned __int8)objc_msgSend(v11, "hasUdpOverTcp");
          objc_release(v20);
          if ( (v23 & 1) == 0 )
            goto LABEL_14;
        }
LABEL_17:
        v15 = &OBJC_CLASS___DLWTcpRelaySocket;
        goto LABEL_18;
      }
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
      v22 = (unsigned int)objc_msgSend(v21, "isEqualToString:", CFSTR("Tailscale"));
      objc_release(v21);
      if ( v22 )
      {
LABEL_12:
        v15 = &OBJC_CLASS___DLWL3UdpRelaySocket;
        goto LABEL_18;
      }
      if ( (unsigned int)objc_msgSend(v11, "supportsRelay") )
      {
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
        v25 = (unsigned int)objc_msgSend(v24, "isEqualToString:", CFSTR("WireGuard"));
        objc_release(v24);
        if ( !v25 )
          goto LABEL_17;
        goto LABEL_12;
      }
    }
    v26 = -[DLWUdpRelaySocket initWithSocketId:delegate:queue:](
            objc_alloc(&OBJC_CLASS___DLWUdpRelaySocket),
            "initWithSocketId:delegate:queue:",
            v12,
            v13,
            v14);
    goto LABEL_20;
  }
  v15 = &OBJC_CLASS___DLWStreamRelaySocket;
LABEL_18:
  v26 = (DLWUdpRelaySocket *)objc_msgSend(
                               objc_alloc(v15),
                               "initWithServer:socketId:delegate:queue:",
                               v11,
                               v12,
                               v13,
                               v14);
LABEL_20:
  v27 = v26;
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  return (DLWRelaySocket *)objc_autoreleaseReturnValue(v27);
}