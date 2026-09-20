// +[DLWHTTPRequestMessage messageWithUrlString:method:] @ 0x1001b023c
id __cdecl +[DLWHTTPRequestMessage messageWithUrlString:method:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x21
  id v6; // x19
  __int64 v7; // x1
  void *v8; // x20

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v8 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPRequestMessage, v7);
  objc_msgSend(v8, "setUrl:", v6);
  objc_release(v6);
  objc_msgSend(v8, "setMethod:", v5);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
