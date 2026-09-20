// -[DLWProxyStream parsePipelineRequestWithData:result:] @ 0x1001974bc
void __cdecl -[DLWProxyStream parsePipelineRequestWithData:result:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  NSMutableData *v6; // x20
  id v7; // x19
  void *v8; // x22
  void *v9; // x22
  void *v10; // x22
  NSString *v11; // x22
  NSString *v12; // x23
  unsigned int v13; // w24
  unsigned int v14; // w25
  NSMutableData *v15; // x22
  NSMutableData *v16; // x22
  NSUInteger v17; // x23
  NSMutableData *v18; // x22
  NSMutableData *v19; // x22
  _QWORD v20[4]; // [xsp+8h] [xbp-118h] BYREF
  id v21; // [xsp+28h] [xbp-F8h]
  id v22; // [xsp+30h] [xbp-F0h] BYREF
  id location; // [xsp+38h] [xbp-E8h] BYREF
  _QWORD v24[6]; // [xsp+40h] [xbp-E0h] BYREF
  __int64 v25; // [xsp+70h] [xbp-B0h] BYREF
  __int64 *v26; // [xsp+78h] [xbp-A8h]
  __int64 v27; // [xsp+80h] [xbp-A0h]
  __int64 (__fastcall *v28)(); // [xsp+88h] [xbp-98h]
  __int64 (__fastcall *v29)(); // [xsp+90h] [xbp-90h]
  id v30; // [xsp+98h] [xbp-88h]
  __int64 v31; // [xsp+A0h] [xbp-80h] BYREF
  __int64 *v32; // [xsp+A8h] [xbp-78h]
  __int64 v33; // [xsp+B0h] [xbp-70h]
  __int64 (__fastcall *v34)(); // [xsp+B8h] [xbp-68h]
  __int64 (__fastcall *v35)(); // [xsp+C0h] [xbp-60h]
  id v36; // [xsp+C8h] [xbp-58h]

  v6 = (NSMutableData *)objc_retain(a3);
  v7 = objc_retain(a4);
  v31 = 0;
  v32 = &v31;
  v33 = 0x3032000000LL;
  v34 = sub_10019792C;
  v35 = sub_10019793C;
  v36 = 0;
  v25 = 0;
  v26 = &v25;
  v27 = 0x3032000000LL;
  v28 = sub_10019792C;
  v29 = sub_10019793C;
  v30 = 0;
  if ( (unsigned int)objc_msgSend(v7, "isReject") )
  {
    -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
    -[DLWProxyStream rejectWithResult:](self, "rejectWithResult:", v7);
    goto LABEL_18;
  }
  if ( (unsigned int)objc_msgSend(v7, "isRedirect") )
  {
    -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
    -[DLWProxyStream redirect:](self, "redirect:", v8);
    objc_release(v8);
    goto LABEL_18;
  }
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "url"));
    v24[0] = _NSConcreteStackBlock;
    v24[1] = 3254779904LL;
    v24[2] = sub_100197944;
    v24[3] = &unk_10071D230;
    v24[4] = &v31;
    v24[5] = &v25;
    -[DLWScriptStream rewriteRequestWithUrl:block:](self, "rewriteRequestWithUrl:block:", v10, v24);
    objc_release(v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastHost](self, "lastHost"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  if ( !-[NSString isEqualToString:](v11, "isEqualToString:", v12) )
  {
    objc_release(v12);
    objc_release(v11);
    goto LABEL_12;
  }
  if ( -[DLWScriptStream lastPort](self, "lastPort") )
  {
    v13 = -[DLWScriptStream lastPort](self, "lastPort");
    v14 = -[DLWScriptStream port](self, "port");
    objc_release(v12);
    objc_release(v11);
    if ( v13 == v14 )
      goto LABEL_14;
LABEL_12:
    -[DLWProxyStream backendCloseSocket](self, "backendCloseSocket");
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v6);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    -[NSMutableData rewriteRequestWithHost:path:hop:](
      v15,
      "rewriteRequestWithHost:path:hop:",
      v32[5],
      v26[5],
      -[DLWScriptStream hasHopRequest](self, "hasHopRequest"));
    objc_release(v15);
    objc_initWeak(&location, self);
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_1001979C0;
    v20[3] = &unk_100718F80;
    objc_copyWeak(&v22, &location);
    v21 = objc_retain(v7);
    -[DLWScriptStream scriptRequestWithBlock:](self, "scriptRequestWithBlock:", v20);
    objc_release(v21);
    objc_destroyWeak(&v22);
    objc_destroyWeak(&location);
    goto LABEL_18;
  }
  objc_release(v12);
  objc_release(v11);
LABEL_14:
  -[DLWScriptStream startScriptStream](self, "startScriptStream");
  -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v7);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v17 = -[NSMutableData length](v16, "length");
  objc_release(v16);
  if ( v17 )
  {
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v6);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    -[NSMutableData rewriteRequestWithHost:path:hop:](
      v18,
      "rewriteRequestWithHost:path:hop:",
      v32[5],
      v26[5],
      -[DLWScriptStream hasHopRequest](self, "hasHopRequest"));
    objc_release(v18);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    objc_release(v6);
    -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
  }
  else
  {
    v19 = objc_retainAutoreleasedReturnValue(
            -[NSMutableData replaceRequestWithHost:path:hop:](
              v6,
              "replaceRequestWithHost:path:hop:",
              v32[5],
              v26[5],
              -[DLWScriptStream hasHopRequest](self, "hasHopRequest")));
    objc_release(v6);
  }
  v6 = v19;
  -[DLWProxyStream parseLocalData:](self, "parseLocalData:", v19);
LABEL_18:
  _Block_object_dispose(&v25, 8);
  objc_release(v30);
  _Block_object_dispose(&v31, 8);
  objc_release(v36);
  objc_release(v7);
  objc_release(v6);
}
