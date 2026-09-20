// -[DLWOpenConnectSocket applyTunnelConfigurationFromResponse] @ 0x1001223b4 size=0x43c
void __cdecl -[DLWOpenConnectSocket applyTunnelConfigurationFromResponse](DLWOpenConnectSocket *self, SEL a2)
{
  DLWHTTPMessage *v3; // x19
  id v4; // x20
  __int64 v5; // x1
  __int64 v6; // x20
  __int64 v7; // x1
  void *v8; // x22
  DLWHTTPMessage *v9; // x19
  id v10; // x23
  int v11; // w0
  NSMutableSet *v12; // x19
  DLWHTTPMessage *v13; // x19
  id v14; // x24
  DLWHTTPMessage *v15; // x19
  id v16; // x25
  DLWHTTPMessage *v17; // x19
  id v18; // x26
  DLWHTTPMessage *v19; // x19
  DLWHTTPMessage *v20; // x19
  id v21; // x27
  void *v22; // x20
  DLWHTTPMessage *v23; // x19
  id v24; // x28
  DLWHTTPMessage *v25; // x23
  id v26; // x19
  void *v27; // x23
  id v28; // [xsp+0h] [xbp-60h]
  id v29; // [xsp+8h] [xbp-58h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v3, "valueForHeaderField:", CFSTR("X-CSTP-Keepalive")));
  objc_release(v3);
  if ( v4 )
    -[DLWOpenConnectSocket setCstpKeepalive:](self, "setCstpKeepalive:", (unsigned __int16)objc_msgSend(v4, "intValue"));
  v29 = v4;
  v6 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v5);
  v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
  -[DLWOpenConnectSocket addValuesForHeaderField:toArray:](
    self,
    "addValuesForHeaderField:toArray:",
    CFSTR("X-CSTP-Address"),
    v6);
  -[DLWOpenConnectSocket addValuesForHeaderField:toArray:](
    self,
    "addValuesForHeaderField:toArray:",
    CFSTR("X-CSTP-Address-IP6"),
    v6);
  -[DLWOpenConnectSocket addValuesForHeaderField:toArray:](
    self,
    "addValuesForHeaderField:toArray:",
    CFSTR("X-CSTP-DNS"),
    v8);
  -[DLWOpenConnectSocket addValuesForHeaderField:toArray:](
    self,
    "addValuesForHeaderField:toArray:",
    CFSTR("X-CSTP-DNS-IP6"),
    v8);
  -[DLWOpenConnectSocket setCstpMTU:](self, "setCstpMTU:", 1399);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v9, "valueForHeaderField:", CFSTR("X-CSTP-MTU")));
  objc_release(v9);
  if ( v10 )
  {
    v11 = (unsigned int)objc_msgSend(v10, "intValue");
    if ( v11 >= 1 )
      -[DLWOpenConnectSocket setCstpMTU:](self, "setCstpMTU:", (unsigned __int16)v11);
  }
  -[DLWLowSocket setSupportsIPv4:](self, "setSupportsIPv4:", 0);
  -[DLWLowSocket setSupportsIPv6:](self, "setSupportsIPv6:", 0);
  -[DLWLowSocket setPreferIPv6:](self, "setPreferIPv6:", 0);
  self->super.server_ip.addr = 0;
  *(_QWORD *)self->super.server_ip6.addr = 0;
  *(_QWORD *)&self->super.server_ip6.addr[2] = 0;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers"));
  -[NSMutableSet removeAllObjects](v12, "removeAllObjects");
  objc_release(v12);
  -[DLWLowSocket setupNetworkWithAddresses:nameservers:mtu:](
    self,
    "setupNetworkWithAddresses:nameservers:mtu:",
    v6,
    v8,
    -[DLWOpenConnectSocket cstpMTU](self, "cstpMTU"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v13, "valueForHeaderField:", CFSTR("X-CSTP-DPD")));
  objc_release(v13);
  if ( v14 )
    -[DLWOpenConnectSocket setCstpDPD:](self, "setCstpDPD:", (unsigned __int16)objc_msgSend(v14, "intValue"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v15, "valueForHeaderField:", CFSTR("X-DTLS-Port")));
  objc_release(v15);
  if ( v16 )
    -[DLWOpenConnectSocket setDtlsPort:](self, "setDtlsPort:", (unsigned __int16)objc_msgSend(v16, "intValue"));
  v17 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v17, "valueForHeaderField:", CFSTR("X-DTLS-Session-ID")));
  objc_release(v17);
  if ( !v18 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v19, "valueForHeaderField:", CFSTR("X-DTLS-App-ID")));
    objc_release(v19);
  }
  -[DLWOpenConnectSocket setDtlsSessionID:](self, "setDtlsSessionID:", v18, v6);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v20, "valueForHeaderField:", CFSTR("X-DTLS-DPD")));
  objc_release(v20);
  if ( v21 )
    -[DLWOpenConnectSocket setDtlsDPD:](self, "setDtlsDPD:", (unsigned __int16)objc_msgSend(v21, "intValue"));
  v22 = v10;
  v23 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v24 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v23, "valueForHeaderField:", CFSTR("X-DTLS-Keepalive")));
  objc_release(v23);
  if ( v24 )
    -[DLWOpenConnectSocket setDtlsKeepalive:](
      self,
      "setDtlsKeepalive:",
      (unsigned __int16)objc_msgSend(v24, "intValue"));
  v25 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v26 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valueForHeaderField:](v25, "valueForHeaderField:", CFSTR("X-DTLS-CipherSuite")));
  objc_release(v25);
  if ( v26 )
  {
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "uppercaseString"));
    -[DLWOpenConnectSocket setCipherSuite:](self, "setCipherSuite:", v27);
    objc_release(v27);
  }
  objc_release(v26);
  objc_release(v24);
  objc_release(v21);
  objc_release(v18);
  objc_release(v16);
  objc_release(v14);
  objc_release(v22);
  objc_release(v8);
  objc_release(v28);
  objc_release(v29);
}