// -[DLWChainSocket tcpSocket:didReadData:withTag:] @ 0x1000851f4 size=0x5fc
void __cdecl -[DLWChainSocket tcpSocket:didReadData:withTag:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v7; // x19
  DLWChainTransport *v8; // x22
  unsigned int v9; // w23
  DLWChainTransport *v10; // x20
  void *v11; // x0
  _BYTE *v12; // x0
  DLWLogger *v13; // x21
  id v14; // x22
  DLWTcpSocket *v15; // x21
  DLWTcpSocketDelegate *v16; // x22
  NSDictionary *v17; // x23
  NSError *v18; // x21
  void *v19; // x0
  unsigned __int8 *v20; // x0
  unsigned __int8 *v21; // x21
  DLWTcpSocket *v22; // x0
  __int64 v23; // x2
  double v24; // d0
  __int64 v25; // x3
  _BYTE *v26; // x0
  DLWLogger *v27; // x21
  id v28; // x22
  const __CFString **v29; // x2
  NSErrorUserInfoKey *v30; // x3
  _BYTE *v31; // x0
  int v32; // w8
  DLWLogger *v33; // x21
  id v34; // x22
  NSDictionary *v35; // x23
  DLWTcpSocket *v36; // x22
  DLWTcpSocketDelegate *v37; // x23
  DLWTcpSocket *v38; // x22
  DLWTcpSocketDelegate *v39; // x23
  DLWTcpSocket *v40; // x24
  int v41; // w8
  NSErrorUserInfoKey v42; // [xsp+18h] [xbp-78h] BYREF
  const __CFString *v43; // [xsp+20h] [xbp-70h] BYREF
  NSErrorUserInfoKey v44; // [xsp+28h] [xbp-68h] BYREF
  const __CFString *v45; // [xsp+30h] [xbp-60h] BYREF
  NSErrorUserInfoKey v46; // [xsp+38h] [xbp-58h] BYREF
  const __CFString *v47; // [xsp+40h] [xbp-50h] BYREF
  NSErrorUserInfoKey v48; // [xsp+48h] [xbp-48h] BYREF
  const __CFString *v49; // [xsp+50h] [xbp-40h] BYREF

  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  v9 = -[DLWChainTransport isActive](v8, "isActive");
  objc_release(v8);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport socketDidReadData:withTag:](v10, "socketDidReadData:withTag:", v7, a5);
LABEL_3:
    v11 = v10;
LABEL_35:
    objc_release(v11);
    goto LABEL_36;
  }
  if ( a5 > -4 )
  {
    if ( a5 != -3 )
    {
      if ( a5 != -2 )
      {
        if ( a5 != -1 )
          goto LABEL_36;
        goto LABEL_21;
      }
      v31 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
      if ( *v31 == 5 )
      {
        v32 = (unsigned __int8)v31[1];
        if ( v32 == 2 )
        {
          -[DLWChainSocket writeChainAuthData](self, "writeChainAuthData");
          goto LABEL_36;
        }
        if ( v32 != 255 )
          goto LABEL_37;
      }
      if ( byte_100804E10 == 1 )
      {
        v33 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v34 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v33, "log:format:", 3, CFSTR("chain socket <%@> socks hello error => %@"), v34, v7);
        objc_release(v34);
        objc_release(v33);
      }
      v42 = NSLocalizedDescriptionKey;
      v43 = CFSTR("socks hello failed");
      v29 = &v43;
      v30 = &v42;
LABEL_33:
      v35 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                v29,
                v30,
                1));
      v18 = objc_retainAutoreleasedReturnValue(
              +[NSError errorWithDomain:code:userInfo:](
                &OBJC_CLASS___NSError,
                "errorWithDomain:code:userInfo:",
                CFSTR("GCDAsyncSocketErrorDomain"),
                -1,
                v35));
      objc_release(v35);
      v36 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
      -[DLWTcpSocket synchronouslySetDelegate:](v36, "synchronouslySetDelegate:", v37);
      objc_release(v37);
      v19 = v36;
LABEL_34:
      objc_release(v19);
      v38 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v39 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v38, "delegate"));
      v40 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocketDelegate tcpSocketDidDisconnect:withError:](v39, "tcpSocketDidDisconnect:withError:", v40, v18);
      objc_release(v40);
      objc_release(v39);
      objc_release(v38);
      -[DLWChainSocket setLastRemoteAddress:](self, "setLastRemoteAddress:", 0);
      v11 = v18;
      goto LABEL_35;
    }
    v26 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
    if ( *v26 != 5 || v26[1] )
    {
      if ( byte_100804E10 == 1 )
      {
        v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v28 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v27, "log:format:", 3, CFSTR("chain socket <%@> socks connect error => %@"), v28, v7);
        objc_release(v28);
        objc_release(v27);
      }
      v48 = NSLocalizedDescriptionKey;
      v49 = CFSTR("socks connect error");
      v29 = &v49;
      v30 = &v48;
      goto LABEL_33;
    }
    v41 = (unsigned __int8)v26[3];
    switch ( v41 )
    {
      case 4:
        v22 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v10 = (DLWChainTransport *)v22;
        v24 = -1.0;
        v23 = 18;
        break;
      case 3:
        v22 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v10 = (DLWChainTransport *)v22;
        v24 = -1.0;
        v23 = 1;
        v25 = -7;
        goto LABEL_20;
      case 1:
        v22 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v10 = (DLWChainTransport *)v22;
        v24 = -1.0;
        v23 = 6;
        break;
      default:
        v46 = NSLocalizedDescriptionKey;
        v47 = CFSTR("socks connect network error");
        v29 = &v47;
        v30 = &v46;
        goto LABEL_33;
    }
LABEL_19:
    v25 = -6;
LABEL_20:
    -[DLWTcpSocket readDataToLength:withTimeout:tag:](v22, "readDataToLength:withTimeout:tag:", v23, v25, v24);
    goto LABEL_3;
  }
  switch ( a5 )
  {
    case -7LL:
      v20 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v7), "bytes");
      if ( !*v20 )
        goto LABEL_21;
      v21 = v20;
      v22 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v10 = (DLWChainTransport *)v22;
      v23 = *v21;
      v24 = -1.0;
      goto LABEL_19;
    case -6LL:
LABEL_21:
      -[DLWChainSocket maybeStartTLS](self, "maybeStartTLS");
      break;
    case -4LL:
      v12 = objc_msgSend(objc_retainAutorelease(v7), "bytes");
      if ( *v12 != 1 || v12[1] )
      {
        if ( byte_100804E10 == 1 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v14 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket uuid](self, "uuid"));
          -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("chain socket <%@> socks auth error => %@"), v14, v7);
          objc_release(v14);
          objc_release(v13);
        }
        v15 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
        -[DLWTcpSocket synchronouslySetDelegate:](v15, "synchronouslySetDelegate:", v16);
        objc_release(v16);
        objc_release(v15);
        v44 = NSLocalizedDescriptionKey;
        v45 = CFSTR("socks auth error");
        v17 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  &v45,
                  &v44,
                  1));
        v18 = objc_retainAutoreleasedReturnValue(
                +[NSError errorWithDomain:code:userInfo:](
                  &OBJC_CLASS___NSError,
                  "errorWithDomain:code:userInfo:",
                  CFSTR("GCDAsyncSocketErrorDomain"),
                  -1,
                  v17));
        v19 = v17;
        goto LABEL_34;
      }
LABEL_37:
      -[DLWChainSocket writeChainConnectData](self, "writeChainConnectData");
      break;
  }
LABEL_36:
  objc_release(v7);
}