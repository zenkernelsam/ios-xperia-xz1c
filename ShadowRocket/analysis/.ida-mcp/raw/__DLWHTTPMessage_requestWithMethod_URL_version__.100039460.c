// +[DLWHTTPMessage requestWithMethod:URL:version:] @ 0x100039460
id __cdecl +[DLWHTTPMessage requestWithMethod:URL:version:](id a1, SEL a2, id a3, id a4, id a5)
{
  id v7; // x22
  id v8; // x19
  id v9; // x20
  DLWHTTPMessage *v10; // x21

  v7 = objc_retain(a5);
  v8 = objc_retain(a4);
  v9 = objc_retain(a3);
  v10 = -[DLWHTTPMessage initWithMethod:URL:version:](
          objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
          "initWithMethod:URL:version:",
          v9,
          v8,
          v7);
  objc_release(v7);
  objc_release(v8);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v10);
}
