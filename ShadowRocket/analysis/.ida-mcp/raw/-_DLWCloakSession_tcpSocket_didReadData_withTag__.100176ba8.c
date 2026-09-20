// -[DLWCloakSession tcpSocket:didReadData:withTag:] @ 0x100176ba8 size=0x8f8
void __cdecl -[DLWCloakSession tcpSocket:didReadData:withTag:](
        DLWCloakSession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  id v9; // x20
  DLWCloakObfs *v10; // x23
  id v11; // x22
  DLWMuxSessionDelegate *v12; // x23
  DLWCloakObfs *v13; // x21
  unsigned int v14; // w22
  __int64 v15; // x2
  double v16; // d0
  void *v17; // x0
  __int64 v18; // x3
  DLWCloakObfs *v19; // x22
  unsigned __int8 v20; // w23
  DLWCloakObfs *v21; // x22
  unsigned int v22; // w23
  int v23; // w8
  DLWLogger *v24; // x22
  NSString *v25; // x23
  DLWMuxSessionDelegate *v26; // x22
  DLWCloakObfs *v27; // x22
  unsigned __int8 v28; // w23
  DLWCloakObfs *v29; // x22
  unsigned int v30; // w23
  DLWLogger *v31; // x22
  NSString *v32; // x23
  DLWMuxSessionDelegate *v33; // x22
  DLWCloakObfs *v34; // x23
  void *v35; // x23
  void *v36; // x24
  DLWMuxSessionDelegate *v37; // x23
  void *v38; // x24
  _BYTE *v39; // x0
  int v40; // w8
  DLWCloakObfs *v41; // x23
  void *v42; // x23
  void *v43; // x24
  DLWMuxSessionDelegate *v44; // x23
  void *v45; // x24
  void *v46; // x0
  int v47; // w8
  DLWLogger *v48; // x22
  NSString *v49; // x21
  void *v50; // x21
  void *v51; // x3
  double v52; // d0
  void *v53; // x0
  void *v54; // x2
  __int64 v55; // x5
  DLWLogger *v56; // x22
  NSString *v57; // x21
  void *v58; // x0
  double v59; // d0
  void *v60; // x0
  __int64 v61; // x2
  __int64 v62; // x3
  DLWLogger *v63; // x23
  NSString *v64; // x21
  void *v65; // x0
  DLWNetworkUsage *v66; // x21
  DLWLogger *v67; // x22
  NSString *v68; // x21
  unsigned __int16 v69; // [xsp+1Ch] [xbp-34h] BYREF
  unsigned __int16 v70; // [xsp+1Eh] [xbp-32h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  -[DLWCloakSession setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( a5 > 5 )
  {
    if ( a5 <= 7 )
    {
      if ( a5 == 6 )
      {
        v39 = objc_msgSend(objc_retainAutorelease(v9), "bytes");
        v40 = *v39 & 0xF;
        v15 = v39[1] & 0x7F;
        if ( (_DWORD)v15 == 126 )
        {
          if ( v40 == 2 )
            v18 = 7;
          else
            v18 = 8;
          v16 = -1.0;
          v17 = v8;
          v15 = 2;
        }
        else
        {
          if ( v40 == 2 )
            v18 = 9;
          else
            v18 = 10;
          v16 = -1.0;
          v17 = v8;
        }
      }
      else
      {
        objc_msgSend(v9, "getBytes:range:", &v70, 0, 2);
        v15 = bswap32(v70) >> 16;
        v16 = -1.0;
        v17 = v8;
        v18 = 9;
      }
    }
    else
    {
      if ( a5 != 8 )
      {
        if ( a5 != 9 )
        {
          if ( a5 == 10 )
          {
            v10 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
            v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs readFrameData:](v10, "readFrameData:", v9));
            objc_release(v10);
            if ( v11 )
            {
              v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
              -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
                v12,
                "muxSession:didDisconnectWithStreamId:",
                self,
                objc_msgSend(v11, "streamId"));
              objc_release(v12);
            }
            else
            {
              if ( byte_100804E10 == 1 )
              {
                v63 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v64 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
                -[DLWLogger log:format:](v63, "log:format:", 3, CFSTR("cloak session <%@> websocket final"), v64);
                objc_release(v64);
                objc_release(v63);
              }
              objc_msgSend(v8, "disconnect");
            }
            goto LABEL_65;
          }
LABEL_35:
          if ( byte_100804E10 != 1 )
            goto LABEL_47;
          goto LABEL_45;
        }
        v41 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs readFrameData:](v41, "readFrameData:", v9));
        objc_release(v41);
        v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "payload"));
        v43 = objc_msgSend(v42, "length");
        objc_release(v42);
        if ( v43 )
        {
          v44 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "payload"));
          -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
            v44,
            "muxSession:didReadData:withStreamId:",
            self,
            v45,
            objc_msgSend(v11, "streamId"));
          objc_release(v45);
        }
        else
        {
          if ( !(unsigned int)objc_msgSend(v11, "closing") )
          {
LABEL_63:
            v59 = -1.0;
            v60 = v8;
            v61 = 2;
            v62 = 6;
            goto LABEL_64;
          }
          v44 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
            v44,
            "muxSession:didDisconnectWithStreamId:",
            self,
            objc_msgSend(v11, "streamId"));
        }
        objc_release(v44);
        goto LABEL_63;
      }
      objc_msgSend(v9, "getBytes:range:", &v69, 0, 2);
      v15 = bswap32(v69) >> 16;
      v16 = -1.0;
      v17 = v8;
      v18 = 10;
    }
LABEL_52:
    objc_msgSend(v17, "readDataToLength:withTimeout:tag:", v15, v18, v16);
    goto LABEL_67;
  }
  if ( a5 <= 3 )
  {
    if ( a5 != 1 )
    {
      if ( a5 != 3 )
        goto LABEL_35;
      v13 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
      v14 = -[DLWCloakObfs readFrameLength:](v13, "readFrameLength:", v9);
      objc_release(v13);
      v15 = v14;
      v16 = -1.0;
      v17 = v8;
      v18 = 4;
      goto LABEL_52;
    }
    v27 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v28 = -[DLWCloakObfs isTLSHandshake:](v27, "isTLSHandshake:", v9);
    objc_release(v27);
    if ( (v28 & 1) != 0 )
    {
      v29 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
      v30 = -[DLWCloakObfs readTLSHandshake:](v29, "readTLSHandshake:", v9);
      objc_release(v29);
      v23 = (unsigned __int8)byte_100804E10;
      if ( v30 )
      {
        if ( byte_100804E10 )
        {
          v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v32 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v31,
            "log:format:",
            3,
            CFSTR("cloak session <%@> handshak success %ld"),
            v32,
            objc_msgSend(v9, "length"));
          objc_release(v32);
          objc_release(v31);
        }
        -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
        v33 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
        -[DLWMuxSessionDelegate muxSessionDidHandshake:](v33, "muxSessionDidHandshake:", self);
        objc_release(v33);
        v16 = -1.0;
        v17 = v8;
        v15 = 5;
        v18 = 3;
        goto LABEL_52;
      }
      goto LABEL_41;
    }
    v58 = objc_msgSend(v9, "length");
    v47 = (unsigned __int8)byte_100804E10;
    if ( (unsigned __int64)v58 > 0x1000 )
      goto LABEL_44;
    if ( byte_100804E10 )
    {
      v67 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v68 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v67, "log:format:", 3, CFSTR("cloak session <%@> handshak smaller"), v68);
      objc_release(v68);
      objc_release(v67);
    }
    v50 = objc_msgSend(v9, "mutableCopy");
    v51 = objc_msgSend(v9, "length");
    v52 = -1.0;
    v53 = v8;
    v54 = v50;
    v55 = 1;
LABEL_71:
    objc_msgSend(v53, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", v54, v51, 0, v55, v52);
    v65 = v50;
    goto LABEL_66;
  }
  if ( a5 == 4 )
  {
    v34 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs readFrameData:](v34, "readFrameData:", v9));
    objc_release(v34);
    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "payload"));
    v36 = objc_msgSend(v35, "length");
    objc_release(v35);
    if ( v36 )
    {
      v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "payload"));
      -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
        v37,
        "muxSession:didReadData:withStreamId:",
        self,
        v38,
        objc_msgSend(v11, "streamId"));
      objc_release(v38);
    }
    else
    {
      if ( !(unsigned int)objc_msgSend(v11, "closing") )
      {
LABEL_56:
        v59 = -1.0;
        v60 = v8;
        v61 = 5;
        v62 = 3;
LABEL_64:
        objc_msgSend(v60, "readDataToLength:withTimeout:tag:", v61, v62, v59);
LABEL_65:
        v65 = v11;
LABEL_66:
        objc_release(v65);
        goto LABEL_67;
      }
      v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
        v37,
        "muxSession:didDisconnectWithStreamId:",
        self,
        objc_msgSend(v11, "streamId"));
    }
    objc_release(v37);
    goto LABEL_56;
  }
  v19 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
  v20 = -[DLWCloakObfs isWebsocketHandshake:](v19, "isWebsocketHandshake:", v9);
  objc_release(v19);
  if ( (v20 & 1) != 0 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs"));
    v22 = -[DLWCloakObfs readWebsocketHandshake:](v21, "readWebsocketHandshake:", v9);
    objc_release(v21);
    v23 = (unsigned __int8)byte_100804E10;
    if ( v22 )
    {
      if ( byte_100804E10 )
      {
        v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v24,
          "log:format:",
          3,
          CFSTR("cloak session <%@> handshak success %ld"),
          v25,
          objc_msgSend(v9, "length"));
        objc_release(v25);
        objc_release(v24);
      }
      -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
      v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSessionDidHandshake:](v26, "muxSessionDidHandshake:", self);
      objc_release(v26);
      v16 = -1.0;
      v17 = v8;
      v15 = 2;
      v18 = 6;
      goto LABEL_52;
    }
LABEL_41:
    if ( v23 )
    {
      v56 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v57 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v56, "log:format:", 3, CFSTR("cloak session <%@> handshak failed"), v57);
LABEL_46:
      objc_release(v57);
      objc_release(v56);
      goto LABEL_47;
    }
    goto LABEL_47;
  }
  v46 = objc_msgSend(v9, "length");
  v47 = (unsigned __int8)byte_100804E10;
  if ( (unsigned __int64)v46 <= 0x1000 )
  {
    if ( byte_100804E10 )
    {
      v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v49 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v48, "log:format:", 3, CFSTR("cloak session <%@> handshak smaller"), v49);
      objc_release(v49);
      objc_release(v48);
    }
    v50 = objc_msgSend(v9, "mutableCopy");
    v51 = objc_msgSend(v9, "length");
    v52 = -1.0;
    v53 = v8;
    v54 = v50;
    v55 = 5;
    goto LABEL_71;
  }
LABEL_44:
  if ( v47 )
  {
LABEL_45:
    v56 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v57 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v56, "log:format:", 3, CFSTR("cloak session <%@> invalid data"), v57);
    goto LABEL_46;
  }
LABEL_47:
  objc_msgSend(v8, "disconnect");
LABEL_67:
  v66 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v66, "proxyInBytes:", objc_msgSend(v9, "length"));
  objc_release(v66);
  objc_release(v9);
  objc_release(v8);
}