// +[DLWHTTPResponseMessage messageFromHTTPMessage:requiresBody:binaryBodyMode:] @ 0x1001b0864
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWHTTPResponseMessage messageFromHTTPMessage:requiresBody:binaryBodyMode:](
        id a1,
        SEL a2,
        id a3,
        bool a4,
        bool a5)
{
  _BOOL8 v5; // x19
  _BOOL8 v6; // x22
  id v7; // x20
  __int64 v8; // x1
  void *v9; // x21
  void *v10; // x0
  void *v11; // x22
  void *v12; // x22
  void *v13; // x22

  v5 = a5;
  v6 = a4;
  v7 = objc_retain(a3);
  v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPResponseMessage, v8);
  objc_msgSend(v9, "setRequiresBody:", v6);
  objc_msgSend(v9, "setStatus:", (unsigned __int16)objc_msgSend(v7, "statusCode"));
  if ( v6 )
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "unzipBody"));
  else
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "body"));
  v11 = v10;
  objc_msgSend(v9, "setData:", v10);
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "allHeaderFields"));
  objc_msgSend(v9, "setHeaders:", v12);
  objc_release(v12);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "version"));
  objc_msgSend(v9, "setVersion:", v13);
  objc_release(v13);
  objc_msgSend(v9, "setBinaryBodyMode:", v5);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v9);
}
