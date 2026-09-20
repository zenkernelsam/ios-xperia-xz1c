// -[DLWTcpStream mitmParseRequestWithResult:] @ 0x10017e774
void __cdecl -[DLWTcpStream mitmParseRequestWithResult:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21
  void *v6; // x22
  void *v7; // x22
  void *v8; // x22
  _QWORD v9[5]; // [xsp+8h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "needsResolve") )
  {
    -[DLWTcpStream scriptRequestWithResult:](self, "scriptRequestWithResult:", v4);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
    objc_msgSend(v4, "maybeVpnWithHost:", v5);
    if ( (unsigned int)objc_msgSend(v4, "isReject") )
    {
      -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
      -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v4);
      -[DLWTcpStream rejectWithResult:](self, "rejectWithResult:", v4);
    }
    else if ( (unsigned int)objc_msgSend(v4, "isRedirect") )
    {
      -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", 0);
      -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v4);
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "url"));
      -[DLWTcpStream redirect:](self, "redirect:", v6);
      objc_release(v6);
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "url"));
      objc_release(v7);
      if ( v7 )
      {
        v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "url"));
        v9[0] = _NSConcreteStackBlock;
        v9[1] = 3254779904LL;
        v9[2] = sub_10017E8FC;
        v9[3] = &unk_10071D128;
        v9[4] = self;
        -[DLWScriptStream rewriteRequestWithUrl:block:](self, "rewriteRequestWithUrl:block:", v8, v9);
        objc_release(v8);
      }
      -[DLWTcpStream scriptRequestWithResult:](self, "scriptRequestWithResult:", v4);
    }
    objc_release(v5);
  }
  objc_release(v4);
}
