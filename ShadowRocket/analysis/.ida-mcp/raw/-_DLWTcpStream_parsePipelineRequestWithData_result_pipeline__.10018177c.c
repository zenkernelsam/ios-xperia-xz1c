// -[DLWTcpStream parsePipelineRequestWithData:result:pipeline:] @ 0x10018177c
void __cdecl -[DLWTcpStream parsePipelineRequestWithData:result:pipeline:](
        DLWTcpStream *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL4 v5; // w22
  id v8; // x21
  id v9; // x19
  id v10; // x23
  void *v11; // x22
  void *v12; // x23
  void *v13; // x24
  _QWORD v14[4]; // [xsp+8h] [xbp-68h] BYREF
  id v15; // [xsp+28h] [xbp-48h]
  DLWTcpStream *v16; // [xsp+30h] [xbp-40h]
  bool v17; // [xsp+38h] [xbp-38h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  -[DLWScriptStream setLastResult:](self, "setLastResult:", v9);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xEFFFFFFF);
  if ( (unsigned int)objc_msgSend(v9, "needsResolve") )
  {
LABEL_2:
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "replaceRequestWithHop:", -[DLWScriptStream hasHopRequest](self, "hasHopRequest")));
    objc_release(v8);
    if ( v5 && self->mitmSSLRef )
      -[DLWTcpStream prependMitmPendingData:](self, "prependMitmPendingData:", v10);
    else
      -[DLWTcpStream prependPendingData:](self, "prependPendingData:", v10);
    goto LABEL_8;
  }
  if ( (unsigned int)objc_msgSend(v9, "isReject") )
  {
    -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v9);
    -[DLWTcpStream rejectWithResult:](self, "rejectWithResult:", v9);
LABEL_11:
    v10 = v8;
    goto LABEL_12;
  }
  if ( (unsigned int)objc_msgSend(v9, "isRedirect") )
  {
    -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v9);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "url"));
    -[DLWTcpStream redirect:](self, "redirect:", v11);
    objc_release(v11);
    goto LABEL_11;
  }
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "url"));
  objc_release(v12);
  if ( !v12 )
    goto LABEL_2;
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "url"));
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100181974;
  v14[3] = &unk_10071D1D0;
  v10 = objc_retain(v8);
  v15 = v10;
  v16 = self;
  v17 = v5;
  -[DLWScriptStream rewriteRequestWithUrl:block:](self, "rewriteRequestWithUrl:block:", v13, v14);
  objc_release(v13);
  objc_release(v15);
LABEL_8:
  -[DLWTcpStream scriptRequestWithResult:](self, "scriptRequestWithResult:", v9);
LABEL_12:
  objc_release(v9);
  objc_release(v10);
}
