// +[DLWHTTPMessage responseWithStatusCode:statusLine:version:] @ 0x1000394ec
id __cdecl +[DLWHTTPMessage responseWithStatusCode:statusLine:version:](id a1, SEL a2, signed __int64 a3, id a4, id a5)
{
  id v7; // x22
  id v8; // x19
  DLWHTTPMessage *v9; // x20

  v7 = objc_retain(a5);
  v8 = objc_retain(a4);
  v9 = -[DLWHTTPMessage initWithStatusCode:statusLine:version:](
         objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
         "initWithStatusCode:statusLine:version:",
         a3,
         v8,
         v7);
  objc_release(v7);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
