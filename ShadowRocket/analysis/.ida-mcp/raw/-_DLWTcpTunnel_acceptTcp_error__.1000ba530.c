// -[DLWTcpTunnel acceptTcp:error:] @ 0x1000ba530 size=0x574
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpTunnel acceptTcp:error:](DLWTcpTunnel *self, SEL a2, tcp_pcb *a3, char a4)
{
  __int64 v4; // x20
  NSString *v7; // x20
  DLWLogger *v8; // x22
  NSMutableDictionary *v9; // x21
  __int64 v10; // x0
  __int64 v11; // x20
  DLWLogger *v12; // x21
  unsigned int v13; // w22
  NSString *v14; // x22
  __int64 v15; // x23
  unsigned int v16; // w22
  _DWORD *v17; // x0
  DLWDNSContext *v18; // x23
  DLWLogger *v19; // x23
  DLWTcpStream *v20; // x23
  NSMutableDictionary *v21; // x24
  NSNumber *v22; // x25
  DLWLogger *v23; // x24
  NSNumber *v24; // x25
  NSString *v25; // x26
  __int64 var11; // x27
  NSMutableDictionary *v27; // x19
  NSString *v28; // x0
  unsigned int v29; // w8
  DLWLogger *v30; // x21
  __int64 v31; // x0
  __int64 v32; // x21
  DLWLogger *v33; // x22
  unsigned int v34; // w22
  _DWORD *v35; // x0
  char v36[46]; // [xsp+2Ah] [xbp-86h] BYREF

  v4 = a4;
  if ( !a3 || a4 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("tcp tunnel accept failed (%d) pcb => %p total => %ld"),
        v4,
        a3,
        -[NSMutableDictionary count](v9, "count"));
      objc_release(v9);
      objc_release(v8);
    }
  }
  else
  {
    if ( -[DLWTcpTunnel running](self, "running") )
    {
      if ( a3->var0.type == 6 )
      {
        if ( !a3->var0.u_addr.ip6.addr[0] && !a3->var0.u_addr.ip6.addr[1] )
        {
          v29 = a3->var0.u_addr.ip6.addr[2];
          if ( v29 == 0xFFFF || v29 == -65536 )
          {
            if ( inet_ntop(2, &a3->var0.u_addr.ip4 + 3, v36, 0x10u) )
              v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v36));
            else
              v7 = 0;
            v34 = a3->var0.u_addr.ip6.addr[3];
            v35 = (_DWORD *)sub_100045F34();
            if ( (v35[1] & v34) != *v35 )
            {
              v14 = 0;
LABEL_49:
              v15 = 0;
              goto LABEL_27;
            }
LABEL_22:
            v18 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
            v14 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWDNSContext domainOfAddress:](v18, "domainOfAddress:", v7));
            objc_release(v18);
            if ( !v14 )
            {
              if ( byte_100804E10 )
              {
                v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                -[DLWLogger log:format:](
                  v30,
                  "log:format:",
                  0,
                  CFSTR("tcp tunnel invalid dummy ip %@:%hu"),
                  v7,
                  a3->var11);
                objc_release(v30);
              }
              v31 = tcp_close(a3);
              if ( (_DWORD)v31 )
              {
                if ( byte_100804E10 == 1 )
                {
                  v32 = v31;
                  v33 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                  -[DLWLogger log:format:](v33, "log:format:", 0, CFSTR("tcp tunnel tcp_close failed (%d)"), v32);
                  objc_release(v33);
                }
                tcp_abort(a3);
              }
              v28 = v7;
              goto LABEL_33;
            }
            if ( byte_100804E10 )
            {
              v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v19, "log:format:", 3, CFSTR("tcp tunnel dummy ip %@ => %@"), v7, v14);
              objc_release(v19);
            }
            goto LABEL_49;
          }
        }
        if ( inet_ntop(30, a3, v36, 0x2Eu) )
          v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v36));
        else
          v7 = 0;
LABEL_26:
        v15 = 0;
        v14 = 0;
        goto LABEL_27;
      }
      if ( !a3->var0.type )
      {
        if ( inet_ntop(2, a3, v36, 0x10u) )
          v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v36));
        else
          v7 = 0;
        v13 = a3->var0.u_addr.ip6.addr[0];
        if ( v13 == *(_DWORD *)(sub_100045F34() + 16) )
        {
          v14 = 0;
          v15 = 1024;
LABEL_27:
          a3->var13 |= 0x40u;
          v20 = -[DLWTcpStream initWithTCP:host:maxReadLength:flags:](
                  objc_alloc(&OBJC_CLASS___DLWTcpStream),
                  "initWithTCP:host:maxReadLength:flags:",
                  a3,
                  v7,
                  -[DLWTcpTunnel maxReadLength](self, "maxReadLength"),
                  v15);
          v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](v20, "uuid"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v21, "setObject:forKeyedSubscript:", v20, v22);
          objc_release(v22);
          objc_release(v21);
          -[DLWTcpStream startWithDomain:](v20, "startWithDomain:", v14);
          if ( byte_100804E10 == 1 )
          {
            v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](v20, "uuid"));
            if ( v14 )
              v25 = v14;
            else
              v25 = v7;
            var11 = a3->var11;
            v27 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
            -[DLWLogger log:format:](
              v23,
              "log:format:",
              3,
              CFSTR("tcp stream <%@> start host => %@ port => %hu total => %ld"),
              v24,
              v25,
              var11,
              -[NSMutableDictionary count](v27, "count"));
            objc_release(v27);
            objc_release(v24);
            objc_release(v23);
          }
          objc_release(v20);
          objc_release(v7);
          v28 = v14;
LABEL_33:
          objc_release(v28);
          return;
        }
        v16 = a3->var0.u_addr.ip6.addr[0];
        v17 = (_DWORD *)sub_100045F34();
        if ( (v17[1] & v16) == *v17 )
          goto LABEL_22;
        goto LABEL_26;
      }
    }
    v10 = tcp_close(a3);
    if ( (_DWORD)v10 )
    {
      if ( byte_100804E10 == 1 )
      {
        v11 = v10;
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v12, "log:format:", 0, CFSTR("tcp tunnel tcp_close failed (%d)"), v11);
        objc_release(v12);
      }
      tcp_abort(a3);
    }
  }
}