// -[DLWTcpStream parsePipelineRequestWithData:result:] @ 0x100182cc4
void __cdecl -[DLWTcpStream parsePipelineRequestWithData:result:](DLWTcpStream *self, SEL a2, id a3, id a4)
{
  NSMutableData *v6; // x21
  id v7; // x19
  NSString *v8; // x22
  void *v9; // x22
  void *v10; // x22
  void *v11; // x22
  NSString *v12; // x22
  NSString *v13; // x23
  unsigned int v14; // w24
  unsigned int v15; // w25
  NSMutableData *v16; // x22
  NSMutableData *v17; // x22
  NSUInteger v18; // x23
  NSMutableData *v19; // x22
  NSMutableData *v20; // x22
  __int64 v21; // x22
  __int64 *v22; // x8
  _QWORD v23[6]; // [xsp+0h] [xbp-D0h] BYREF
  __int64 v24; // [xsp+30h] [xbp-A0h] BYREF
  __int64 *v25; // [xsp+38h] [xbp-98h]
  __int64 v26; // [xsp+40h] [xbp-90h]
  __int64 (__fastcall *v27)(); // [xsp+48h] [xbp-88h]
  __int64 (__fastcall *v28)(); // [xsp+50h] [xbp-80h]
  id v29; // [xsp+58h] [xbp-78h]
  __int64 v30; // [xsp+60h] [xbp-70h] BYREF
  __int64 *v31; // [xsp+68h] [xbp-68h]
  __int64 v32; // [xsp+70h] [xbp-60h]
  __int64 (__fastcall *v33)(); // [xsp+78h] [xbp-58h]
  __int64 (__fastcall *v34)(); // [xsp+80h] [xbp-50h]
  id v35; // [xsp+88h] [xbp-48h]

  v6 = (NSMutableData *)objc_retain(a3);
  v7 = objc_retain(a4);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xEFFFFFFF);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  objc_msgSend(v7, "maybeVpnWithHost:", v8);
  objc_release(v8);
  -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v7);
  if ( !(unsigned int)objc_msgSend(v7, "isReject") )
  {
    if ( (unsigned int)objc_msgSend(v7, "isRedirect") )
    {
      -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
      -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
      -[DLWTcpStream redirect:](self, "redirect:", v9);
      objc_release(v9);
      goto LABEL_31;
    }
    v30 = 0;
    v31 = &v30;
    v32 = 0x3032000000LL;
    v33 = sub_100183160;
    v34 = sub_100183170;
    v35 = 0;
    v24 = 0;
    v25 = &v24;
    v26 = 0x3032000000LL;
    v27 = sub_100183160;
    v28 = sub_100183170;
    v29 = 0;
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
      v23[0] = _NSConcreteStackBlock;
      v23[1] = 3254779904LL;
      v23[2] = sub_100183178;
      v23[3] = &unk_10071D230;
      v23[4] = &v24;
      v23[5] = &v30;
      -[DLWScriptStream rewriteRequestWithUrl:block:](self, "rewriteRequestWithUrl:block:", v11, v23);
      objc_release(v11);
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastHost](self, "lastHost"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    if ( -[NSString isEqualToString:](v12, "isEqualToString:", v13) )
    {
      if ( !-[DLWScriptStream lastPort](self, "lastPort") )
      {
        objc_release(v13);
        objc_release(v12);
        goto LABEL_17;
      }
      v14 = -[DLWScriptStream lastPort](self, "lastPort");
      v15 = -[DLWScriptStream port](self, "port");
      objc_release(v13);
      objc_release(v12);
      if ( v14 == v15 )
      {
LABEL_17:
        -[DLWScriptStream startScriptStream](self, "startScriptStream");
        v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
        v18 = -[NSMutableData length](v17, "length");
        objc_release(v17);
        if ( v18 )
        {
          v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
          -[NSMutableData appendData:](v19, "appendData:", v6);
          objc_release(v19);
          v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
          objc_release(v6);
          v6 = v20;
        }
        -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
        -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
        v21 = v25[5];
        if ( self->mitmSSLRef )
        {
          v22 = v31;
          if ( !v21 )
          {
            if ( !v31[5] )
            {
              v16 = v6;
LABEL_25:
              if ( -[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
              {
                -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v16);
              }
              else
              {
                if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
                  -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v16);
                -[DLWTcpStream writeRemoteWithData:](self, "writeRemoteWithData:", v16);
              }
              goto LABEL_30;
            }
            v21 = 0;
          }
        }
        else
        {
          v22 = v31;
        }
        v16 = objc_retainAutoreleasedReturnValue(
                -[NSMutableData replaceRequestWithHost:path:hop:](
                  v6,
                  "replaceRequestWithHost:path:hop:",
                  v21,
                  v22[5],
                  -[DLWScriptStream hasHopRequest](self, "hasHopRequest")));
        objc_release(v6);
        goto LABEL_25;
      }
    }
    else
    {
      objc_release(v13);
      objc_release(v12);
    }
    -[DLWTcpStream backendCloseSocket](self, "backendCloseSocket");
    v16 = objc_retainAutoreleasedReturnValue(
            -[NSMutableData replaceRequestWithHost:path:hop:](
              v6,
              "replaceRequestWithHost:path:hop:",
              v25[5],
              v31[5],
              -[DLWScriptStream hasHopRequest](self, "hasHopRequest")));
    objc_release(v6);
    if ( self->mitmSSLRef )
      -[DLWTcpStream prependMitmPendingData:](self, "prependMitmPendingData:", v16);
    else
      -[DLWTcpStream prependPendingData:](self, "prependPendingData:", v16);
    -[DLWTcpStream scriptRequestWithResult:](self, "scriptRequestWithResult:", v7);
LABEL_30:
    _Block_object_dispose(&v24, 8);
    objc_release(v29);
    _Block_object_dispose(&v30, 8);
    objc_release(v35);
    v6 = v16;
    goto LABEL_31;
  }
  -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
  -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
  -[DLWTcpStream rejectWithResult:](self, "rejectWithResult:", v7);
LABEL_31:
  objc_release(v7);
  objc_release(v6);
}
