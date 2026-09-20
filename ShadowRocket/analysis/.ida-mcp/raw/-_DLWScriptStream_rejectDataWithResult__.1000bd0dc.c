// -[DLWScriptStream rejectDataWithResult:] @ 0x1000bd0dc
id __cdecl -[DLWScriptStream rejectDataWithResult:](DLWScriptStream *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x21
  id v7; // x19
  unsigned __int64 v8; // x21
  unsigned __int64 v9; // x8
  int v10; // w9
  int v11; // w20
  id v12; // x0
  DLWLogger *v13; // x20
  NSNumber *v14; // x21
  NSString *v15; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
  objc_release(v5);
  if ( !v5 )
  {
    v8 = (unsigned __int64)objc_msgSend(v4, "value");
    objc_release(v4);
    v9 = v8 >> 8;
    if ( (v8 & 0x10) != 0 )
      v10 = 63;
    else
      v10 = 15;
    v11 = v10 & v9;
    if ( (v10 & (unsigned int)v9) == 6 )
      goto LABEL_7;
    if ( ((unsigned int)-[DLWScriptStream isPlainHTTPProxyRequest](self, "isPlainHTTPProxyRequest") & 1) == 0 )
    {
      if ( v11 && byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
        -[DLWLogger log:format:](
          v13,
          "log:format:",
          3,
          CFSTR("stream <%@> http connect reject must response 404 status or enable mitm for %@"),
          v14,
          v15);
        objc_release(v15);
        objc_release(v14);
        objc_release(v13);
      }
      v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectNoneData](self, "rejectNoneData"));
      goto LABEL_18;
    }
    if ( v11 > 4 )
    {
      if ( (unsigned int)(v11 - 6) < 2 )
      {
LABEL_7:
        v7 = 0;
        return objc_autoreleaseReturnValue(v7);
      }
      if ( v11 == 8 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectVideoData](self, "rejectVideoData"));
        goto LABEL_18;
      }
    }
    else
    {
      if ( (unsigned int)(v11 - 3) < 2 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectGIFData](self, "rejectGIFData"));
        goto LABEL_18;
      }
      if ( v11 == 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectDictData](self, "rejectDictData"));
        goto LABEL_18;
      }
      if ( v11 == 2 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectArrayData](self, "rejectArrayData"));
LABEL_18:
        v7 = v12;
        return objc_autoreleaseReturnValue(v7);
      }
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream reject200Data](self, "reject200Data"));
    goto LABEL_18;
  }
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
  objc_release(v4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectDataWithName:](self, "rejectDataWithName:", v6));
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
