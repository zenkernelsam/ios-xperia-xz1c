// +[DLWHTTPRequestMessage messageFromHTTPMessage:url:requiresBody:binaryBodyMode:] @ 0x1001b00b8
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWHTTPRequestMessage messageFromHTTPMessage:url:requiresBody:binaryBodyMode:](
        id a1,
        SEL a2,
        id a3,
        id a4,
        bool a5,
        bool a6)
{
  _BOOL8 v6; // x23
  _BOOL8 v7; // x22
  id v9; // x19
  id v10; // x20
  __int64 v11; // x1
  void *v12; // x21
  void *v13; // x24
  const __CFString *v14; // x0
  __CFString *v15; // x24
  const __CFString *v16; // x2
  void *v17; // x0
  void *v18; // x22
  void *v19; // x22
  void *v20; // x22

  v6 = a6;
  v7 = a5;
  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v12 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPRequestMessage, v11);
  objc_msgSend(v12, "setRequiresBody:", v7);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "method"));
  objc_msgSend(v12, "setMethod:", v13);
  objc_release(v13);
  if ( v10 )
  {
    objc_msgSend(v12, "setUrl:", v10);
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "URL"));
    v15 = (__CFString *)v14;
    if ( v14 )
      v16 = v14;
    else
      v16 = &stru_100735290;
    objc_msgSend(v12, "setUrl:", v16);
    objc_release(v15);
  }
  objc_msgSend(v12, "setBinaryBodyMode:", v6);
  if ( v7 )
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "unzipBody"));
  else
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "body"));
  v18 = v17;
  objc_msgSend(v12, "setData:", v17);
  objc_release(v18);
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "allHeaderFields"));
  objc_msgSend(v12, "setHeaders:", v19);
  objc_release(v19);
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "version"));
  objc_msgSend(v12, "setVersion:", v20);
  objc_release(v20);
  objc_release(v10);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v12);
}
