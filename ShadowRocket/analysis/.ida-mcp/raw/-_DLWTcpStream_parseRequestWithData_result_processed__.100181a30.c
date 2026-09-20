// -[DLWTcpStream parseRequestWithData:result:processed:] @ 0x100181a30
void __cdecl -[DLWTcpStream parseRequestWithData:result:processed:](DLWTcpStream *self, SEL a2, id a3, id a4, bool a5)
{
  _BOOL4 v5; // w22
  id v8; // x19
  id v9; // x20
  void *v10; // x22
  id v11; // x0
  void *v12; // x22
  void *v13; // x22
  _QWORD v14[4]; // [xsp+0h] [xbp-50h] BYREF
  id v15; // [xsp+20h] [xbp-30h]
  DLWTcpStream *v16; // [xsp+28h] [xbp-28h]

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  -[DLWScriptStream setLastResult:](self, "setLastResult:", v9);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x1000);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xEFFFFFFF);
  if ( !(unsigned int)objc_msgSend(v9, "isReject") )
  {
    if ( v5 )
    {
LABEL_6:
      -[DLWTcpStream processLocalData:](self, "processLocalData:", v8);
      goto LABEL_12;
    }
    if ( (unsigned int)objc_msgSend(v9, "needsResolve") )
    {
LABEL_5:
      -[DLWTcpStream scriptRequestWithResult:](self, "scriptRequestWithResult:", v9);
      goto LABEL_6;
    }
    if ( (unsigned int)objc_msgSend(v9, "isRedirect") )
    {
      -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v9);
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "url"));
      -[DLWTcpStream redirect:](self, "redirect:", v10);
      v11 = v10;
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "url"));
      objc_release(v12);
      if ( !v12 )
        goto LABEL_5;
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "url"));
      v14[0] = _NSConcreteStackBlock;
      v14[1] = 3254779904LL;
      v14[2] = sub_100181BDC;
      v14[3] = &unk_10071D200;
      v15 = objc_retain(v8);
      v16 = self;
      -[DLWScriptStream rewriteRequestWithUrl:block:](self, "rewriteRequestWithUrl:block:", v13, v14);
      objc_release(v13);
      v11 = v15;
    }
    objc_release(v11);
    goto LABEL_12;
  }
  -[DLWTcpStream logRecordWithResult:](self, "logRecordWithResult:", v9);
  -[DLWTcpStream rejectWithResult:](self, "rejectWithResult:", v9);
LABEL_12:
  objc_release(v9);
  objc_release(v8);
}
