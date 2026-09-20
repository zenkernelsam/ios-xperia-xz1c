// -[DLWChainSocket connectToAddress:server:withTimeout:error:] @ 0x10008339c size=0x5a4
bool __cdecl -[DLWChainSocket connectToAddress:server:withTimeout:error:](
        DLWChainSocket *self,
        SEL a2,
        id a3,
        id a4,
        double a5,
        id *a6)
{
  id v10; // x19
  id v11; // x20
  void *v12; // x21
  DLWTcpSocket *v13; // x24
  DLWTcpSocketDelegate *v14; // x25
  id v15; // x0
  void *v16; // x24
  id v17; // x0
  bool v18; // w22
  DLWTcpSocketDelegate *v19; // x26
  DLWChainTransport *v20; // x24
  DLWChainTransport *v21; // x25
  DLWServer *v22; // x24
  _BOOL8 v23; // x25
  DLWTcpSocket *v24; // x26
  DLWChainTransport *v25; // x26
  NSString *v26; // x27
  DLWChainTransport *v27; // x28
  NSString *v28; // x25
  DLWTcpSocket *v29; // x23
  _BOOL8 v30; // x23
  DLWTcpSocket *v31; // x25
  DLWTcpSocket *v32; // x23
  __int64 v33; // x23
  DLWTcpSocket *v34; // x25
  _BOOL8 v35; // x23
  DLWTcpSocket *v36; // x25
  DLWChainServer *v37; // x23
  unsigned int v38; // w25
  DLWChainTransport *v39; // x23
  NSString *v40; // x25
  DLWChainTransport *v41; // x26
  unsigned __int8 v42; // w27
  DLWChainTransport *v43; // x23
  DLWTcpSocketDelegate *v44; // x23
  DLWTcpSocket *v45; // x22
  DLWChainTransport *v46; // x23
  DLWTcpSocket *v47; // x23
  DLWTcpSocket *v48; // x23
  DLWChainTransport *v49; // x25
  NSString *v50; // x26
  DLWChainTransport *v51; // x27
  unsigned __int8 v52; // w28
  id *v54; // [xsp+18h] [xbp-68h]

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "muxForward"));
  if ( v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v13, "delegate"));
    v54 = a6;
    if ( v14 )
    {
      -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", v14);
    }
    else
    {
      v19 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
      -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", v19);
      objc_release(v19);
    }
    objc_release(v14);
    objc_release(v13);
    v20 = -[DLWChainTransport initWithAddress:server:forward:chainSocket:](
            objc_alloc(&OBJC_CLASS___DLWChainTransport),
            "initWithAddress:server:forward:chainSocket:",
            v10,
            v11,
            v12,
            self);
    -[DLWChainSocket setChainTransport:](self, "setChainTransport:", v20);
    objc_release(v20);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport server](v21, "server"));
    objc_release(v21);
    -[DLWChainSocket setServer:](self, "setServer:", v22);
    v23 = -[DLWChainSocket preferOpenSSL](self, "preferOpenSSL");
    v24 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setPreferOpenSSL:](v24, "setPreferOpenSSL:", v23);
    objc_release(v24);
    v25 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport remoteHost](v25, "remoteHost"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    v28 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%@:%hu"),
              v26,
              -[DLWChainTransport remotePort](v27, "remotePort")));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setUserData:](v29, "setUserData:", v28);
    objc_release(v29);
    objc_release(v28);
    objc_release(v27);
    objc_release(v26);
    objc_release(v25);
    v30 = -[DLWServer supportsTFO](v22, "supportsTFO");
    v31 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setFastOpenEnabled:](v31, "setFastOpenEnabled:", v30);
    objc_release(v31);
    v32 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setServer:](v32, "setServer:", v22);
    objc_release(v32);
    v33 = -[DLWChainSocket type](self, "type");
    v34 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setType:](v34, "setType:", v33);
    objc_release(v34);
    v35 = -[DLWChainSocket isDatagram](self, "isDatagram");
    v36 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocket setIsDatagram:](v36, "setIsDatagram:", v35);
    objc_release(v36);
    if ( ((a5 < 5.0) & -[DLWServer supportsL3](v22, "supportsL3")) != 0 )
      a5 = 5.0;
    if ( (unsigned int)-[DLWChainSocket type](self, "type") <= 1
      && (v37 = objc_retainAutoreleasedReturnValue(+[DLWChainServer sharedInstance](&OBJC_CLASS___DLWChainServer, "sharedInstance")),
          v38 = -[DLWChainServer enabled](v37, "enabled"),
          objc_release(v37),
          v38) )
    {
      v39 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
      v40 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport connectHost](v39, "connectHost"));
      v41 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
      v42 = -[DLWChainSocket chainConnectToHost:onPort:withTimeout:error:](
              self,
              "chainConnectToHost:onPort:withTimeout:error:",
              v40,
              -[DLWChainTransport connectPort](v41, "connectPort"),
              v54,
              a5);
      objc_release(v41);
      objc_release(v40);
      objc_release(v39);
      if ( (v42 & 1) == 0 )
      {
LABEL_14:
        v43 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
        -[DLWChainTransport teardown](v43, "teardown");
        objc_release(v43);
        -[DLWChainSocket setChainTransport:](self, "setChainTransport:", 0);
        v44 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
        v45 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        -[DLWTcpSocket setDelegate:](v45, "setDelegate:", v44);
        objc_release(v45);
        objc_release(v44);
        v18 = 0;
LABEL_17:
        objc_release(v22);
        goto LABEL_19;
      }
    }
    else
    {
      v46 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
      -[DLWChainTransport activate](v46, "activate");
      objc_release(v46);
      v47 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      -[DLWTcpSocket setDelegate:](v47, "setDelegate:", self);
      objc_release(v47);
      v48 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v49 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
      v50 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport connectHost](v49, "connectHost"));
      v51 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
      v52 = -[DLWTcpSocket connectToHost:onPort:withTimeout:error:](
              v48,
              "connectToHost:onPort:withTimeout:error:",
              v50,
              -[DLWChainTransport connectPort](v51, "connectPort"),
              v54,
              a5);
      objc_release(v51);
      objc_release(v50);
      objc_release(v49);
      objc_release(v48);
      if ( (v52 & 1) == 0 )
        goto LABEL_14;
    }
    v18 = 1;
    goto LABEL_17;
  }
  if ( (unsigned int)objc_msgSend(v11, "shouldCloseOnChainMissing") )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransportUnavailableError](self, "chainTransportUnavailableError"));
    v16 = v15;
    if ( a6 )
    {
      v17 = objc_retainAutorelease(v15);
      *a6 = v16;
    }
    -[DLWChainSocket notifyChainTransportFailureWithError:](self, "notifyChainTransportFailureWithError:", v16);
    objc_release(v16);
    v18 = 0;
  }
  else
  {
    -[DLWChainSocket setServerOnly:](self, "setServerOnly:", v11);
    v18 = -[DLWChainSocket connectToAddress:withTimeout:error:](
            self,
            "connectToAddress:withTimeout:error:",
            v10,
            a6,
            a5);
  }
LABEL_19:
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v18;
}