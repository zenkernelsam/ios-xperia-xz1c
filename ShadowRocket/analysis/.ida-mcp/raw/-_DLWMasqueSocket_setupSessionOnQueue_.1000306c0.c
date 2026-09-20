// -[DLWMasqueSocket setupSessionOnQueue] @ 0x1000306c0 size=0x954
void __cdecl -[DLWMasqueSocket setupSessionOnQueue](DLWMasqueSocket *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x22
  id v5; // x19
  DLWServer *v6; // x21
  NSString *v7; // x22
  unsigned __int16 v8; // w25
  DLWServer *v9; // x21
  NSString *v10; // x22
  id v11; // x28
  DLWServer *v12; // x21
  NSString *v13; // x22
  id v14; // x23
  DLWServer *v15; // x21
  DLWServer *v16; // x21
  DLWServer *v17; // x26
  DLWServer *v18; // x21
  NSString *v19; // x22
  DLWServer *v20; // x21
  NSString *v21; // x22
  const __CFString *v22; // x8
  NSUInteger v23; // x28
  DLWLogger *v24; // x21
  NSString *v25; // x22
  DLWServer *v26; // x23
  NSString *v27; // x24
  DLWServer *v28; // x25
  NSString *v29; // x26
  DLWServer *v30; // x23
  NSString *v31; // x24
  NSUInteger v32; // x25
  __CFString *v33; // x22
  DLWServer *v34; // x27
  const __CFString *v35; // x0
  __CFString *v36; // x21
  const __CFString *v37; // x8
  DLWServer *v38; // x21
  NSString *v39; // x22
  __int64 v40; // x23
  int v41; // w8
  DLWServer *v42; // x21
  __CFString *v43; // x0
  __CFString *v44; // x22
  __CFString *v45; // x24
  int v46; // w8
  masque_session *v47; // x0
  DLWServer *v48; // x21
  id v49; // x25
  DLWLogger *v50; // x21
  NSString *v51; // x22
  void *v52; // x23
  void *v53; // x26
  _BOOL8 v54; // x21
  DLWServer *v55; // x23
  NSString *v56; // x26
  OS_dispatch_queue *v57; // x27
  DLWRelaySocket *v58; // x0
  DLWRelaySocket *relaySocket; // x8
  DLWLogger *v60; // x21
  NSString *v61; // x22
  DLWServer *v62; // [xsp+28h] [xbp-138h]
  const __CFString *v63; // [xsp+30h] [xbp-130h]
  NSString *v64; // [xsp+38h] [xbp-128h]
  DLWServer *v65; // [xsp+40h] [xbp-120h]
  id v66; // [xsp+48h] [xbp-118h]
  __CFString *v67; // [xsp+50h] [xbp-110h]
  NSString *v68; // [xsp+58h] [xbp-108h]
  DLWLogger *v69; // [xsp+60h] [xbp-100h]
  unsigned __int16 v70; // [xsp+6Ch] [xbp-F4h]
  id v71; // [xsp+70h] [xbp-F0h]
  unsigned int v72; // [xsp+78h] [xbp-E8h] BYREF
  void *v73; // [xsp+80h] [xbp-E0h]
  unsigned __int16 v74; // [xsp+88h] [xbp-D8h]
  const char *v75; // [xsp+90h] [xbp-D0h]
  const char *v76; // [xsp+98h] [xbp-C8h]
  void *v77; // [xsp+A0h] [xbp-C0h]
  void *v78; // [xsp+A8h] [xbp-B8h]
  void *v79; // [xsp+B0h] [xbp-B0h]
  void *v80; // [xsp+B8h] [xbp-A8h]
  bool v81; // [xsp+C0h] [xbp-A0h]
  char v82; // [xsp+C1h] [xbp-9Fh]
  unsigned __int16 v83; // [xsp+C2h] [xbp-9Eh]
  __int16 v84; // [xsp+C4h] [xbp-9Ch]
  int v85; // [xsp+C8h] [xbp-98h]
  int v86; // [xsp+D0h] [xbp-90h]
  int v87; // [xsp+D4h] [xbp-8Ch]
  DLWMasqueSocket *v88; // [xsp+D8h] [xbp-88h]
  __int64 (__fastcall *v89)(id); // [xsp+E0h] [xbp-80h]
  __int64 (__fastcall *v90)(); // [xsp+E8h] [xbp-78h]
  __int64 (__fastcall *v91)(); // [xsp+F0h] [xbp-70h]
  char v92; // [xsp+F8h] [xbp-68h]
  __int64 (__fastcall *v93)(); // [xsp+100h] [xbp-60h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v3, "host"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSString dlw_trim](v4, "dlw_trim"));
  objc_release(v4);
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer port](v6, "port"));
  v8 = (unsigned __int16)-[NSString intValue](v7, "intValue");
  objc_release(v7);
  objc_release(v6);
  if ( objc_msgSend(v5, "length") && v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer privateKey](v9, "privateKey"));
    v11 = objc_retainAutoreleasedReturnValue(
            -[DLWMasqueSocket decodedKeyDataFromString:name:](
              self,
              "decodedKeyDataFromString:name:",
              v10,
              CFSTR("private key")));
    objc_release(v10);
    objc_release(v9);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer publicKey](v12, "publicKey"));
    v14 = objc_retainAutoreleasedReturnValue(
            -[DLWMasqueSocket decodedKeyDataFromString:name:](
              self,
              "decodedKeyDataFromString:name:",
              v13,
              CFSTR("public key")));
    objc_release(v13);
    objc_release(v12);
    objc_storeStrong((id *)&self->_connectHost, v5);
    self->_connectPort = v8;
    masque_config_init(&v72);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v72 = -[DLWServer h2](v15, "h2");
    objc_release(v15);
    v73 = objc_msgSend(objc_retainAutorelease(v5), "UTF8String");
    v74 = v8;
    v77 = objc_msgSend(objc_retainAutorelease(v11), "bytes");
    v78 = objc_msgSend(v11, "length");
    v79 = objc_msgSend(objc_retainAutorelease(v14), "bytes");
    v71 = v14;
    v80 = objc_msgSend(v14, "length");
    v16 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v81 = -[DLWServer allowInsecure](v16, "allowInsecure") != 0;
    objc_release(v16);
    v82 = 1;
    v83 = -[DLWLowSocket mtu](self, "mtu");
    v84 = 1400;
    v88 = self;
    v89 = sub_100031014;
    v17 = (DLWServer *)&byte_100804E10;
    v90 = sub_1000310DC;
    v91 = sub_1000310FC;
    v92 = byte_100804E10;
    v93 = sub_100031104;
    v18 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWServer link](v18, "link"));
    v76 = -[NSString UTF8String](objc_retainAutorelease(v19), "UTF8String");
    objc_release(v19);
    objc_release(v18);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v20, "peer"));
    v75 = -[NSString UTF8String](objc_retainAutorelease(v21), "UTF8String");
    objc_release(v21);
    objc_release(v20);
    v70 = v8;
    if ( byte_100804E10 == 1 )
    {
      v66 = v11;
      v69 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v68 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      if ( v72 == 1 )
        v22 = CFSTR("h2");
      else
        v22 = CFSTR("h3");
      v63 = v22;
      v65 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v64 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v65, "peer"));
      v23 = -[NSString length](v64, "length");
      if ( v23 )
      {
        v62 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
        v67 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v62, "peer"));
      }
      else
      {
        v67 = CFSTR("<default>");
      }
      v30 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v31 = objc_retainAutoreleasedReturnValue(-[DLWServer link](v30, "link"));
      v32 = -[NSString length](v31, "length");
      if ( v32 )
      {
        v17 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
        v33 = objc_retainAutoreleasedReturnValue(-[DLWServer link](v17, "link"));
      }
      else
      {
        v33 = CFSTR("<default>");
      }
      v34 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v35 = objc_retainAutoreleasedReturnValue(-[DLWServer alpn](v34, "alpn"));
      v36 = (__CFString *)v35;
      v37 = &stru_100735290;
      if ( v35 )
        v37 = v35;
      -[DLWLogger log:format:](
        v69,
        "log:format:",
        3,
        CFSTR("masque <%@> config transport => %@ sni => %@ uri => %@ alpn => %@"),
        v68,
        v63,
        v67,
        v33,
        v37);
      objc_release(v36);
      objc_release(v34);
      if ( v32 )
      {
        objc_release(v33);
        objc_release(v17);
      }
      objc_release(v31);
      objc_release(v30);
      if ( v23 )
      {
        objc_release(v67);
        objc_release(v62);
      }
      objc_release(v64);
      objc_release(v65);
      objc_release(v68);
      objc_release(v69);
      v11 = v66;
    }
    v38 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v39 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v38, "keepalive"));
    v40 = -[NSString integerValue](v39, "integerValue");
    objc_release(v39);
    objc_release(v38);
    v41 = 10;
    if ( v40 > 10 )
      v41 = v40;
    if ( !v40 )
      v41 = 15;
    v86 = 1000 * v41;
    v85 = 2000 * v41;
    v42 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v43 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](v42, "proto"));
    v44 = v43;
    if ( !v43 )
      v43 = CFSTR("cubic");
    v45 = objc_retain(v43);
    objc_release(v44);
    objc_release(v42);
    if ( -[__CFString caseInsensitiveCompare:](v45, "caseInsensitiveCompare:", CFSTR("reno")) )
    {
      if ( -[__CFString caseInsensitiveCompare:](v45, "caseInsensitiveCompare:", CFSTR("bbr")) )
      {
        if ( -[__CFString caseInsensitiveCompare:](v45, "caseInsensitiveCompare:", CFSTR("brutal")) )
          v46 = 1;
        else
          v46 = 3;
      }
      else
      {
        v46 = 2;
      }
      v87 = v46;
    }
    else
    {
      v87 = 0;
    }
    v47 = (masque_session *)masque_session_new(&v72);
    self->_session = v47;
    if ( v47 )
    {
      v48 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v49 = objc_retainAutoreleasedReturnValue(-[DLWServer rawForward](v48, "rawForward"));
      objc_release(v48);
      if ( v49 && byte_100804E10 == 1 )
      {
        v50 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v51 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        v52 = objc_retainAutoreleasedReturnValue(objc_msgSend(v49, "type"));
        v53 = objc_retainAutoreleasedReturnValue(objc_msgSend(v49, "localizedDescription"));
        -[DLWLogger log:format:](
          v50,
          "log:format:",
          3,
          CFSTR("masque <%@> proxy pass type => %@ server => %@"),
          v51,
          v52,
          v53);
        objc_release(v53);
        objc_release(v52);
        objc_release(v51);
        objc_release(v50);
      }
      v54 = v72 == 1;
      v55 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v56 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v55, "uuid"));
      v57 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v58 = objc_retainAutoreleasedReturnValue(
              +[DLWRelaySocket socketWithServer:socketId:transport:delegate:queue:](
                &OBJC_CLASS___DLWRelaySocket,
                "socketWithServer:socketId:transport:delegate:queue:",
                v49,
                v56,
                v54,
                self,
                v57));
      relaySocket = self->_relaySocket;
      self->_relaySocket = v58;
      objc_release(relaySocket);
      objc_release(v57);
      objc_release(v56);
      objc_release(v55);
      -[DLWRelaySocket setDnsRelay:](self->_relaySocket, "setDnsRelay:", -[DLWLowSocket dnsRelay](self, "dnsRelay"));
      -[DLWRelaySocket connectToHost:port:](self->_relaySocket, "connectToHost:port:", v5, v70);
      objc_release(v49);
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v60 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v61 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v60, "log:format:", 0, CFSTR("masque <%@> failed to create session"), v61);
        objc_release(v61);
        objc_release(v60);
      }
      -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", CFSTR("failed to create session"));
    }
    objc_release(v45);
    objc_release(v71);
    objc_release(v11);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v26, "host"));
      v28 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v29 = objc_retainAutoreleasedReturnValue(-[DLWServer port](v28, "port"));
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        0,
        CFSTR("masque <%@> invalid server address => %@:%@"),
        v25,
        v27,
        v29);
      objc_release(v29);
      objc_release(v28);
      objc_release(v27);
      objc_release(v26);
      objc_release(v25);
      objc_release(v24);
    }
    -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", CFSTR("invalid server address"));
  }
  objc_release(v5);
}