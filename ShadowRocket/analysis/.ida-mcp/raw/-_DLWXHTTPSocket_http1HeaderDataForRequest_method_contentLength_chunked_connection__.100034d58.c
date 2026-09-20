// -[DLWXHTTPSocket http1HeaderDataForRequest:method:contentLength:chunked:connection:] @ 0x100034d58
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWXHTTPSocket http1HeaderDataForRequest:method:contentLength:chunked:connection:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        bool a6,
        id a7)
{
  _BOOL8 v7; // x19
  id v12; // x24
  id v13; // x20
  id v14; // x21
  id v15; // x22
  DLWXHTTPConfig *v16; // x25
  NSString *v17; // x26
  id v18; // x19

  v7 = a6;
  v12 = objc_retain(a7);
  v13 = objc_retain(a5);
  v14 = objc_retain(a4);
  v15 = objc_retain(a3);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig authority](v16, "authority"));
  v18 = objc_retainAutoreleasedReturnValue(
          -[DLWXHTTPSocket http1HeaderDataForRequest:method:authority:contentLength:chunked:connection:](
            self,
            "http1HeaderDataForRequest:method:authority:contentLength:chunked:connection:",
            v15,
            v14,
            v17,
            v13,
            v7,
            v12));
  objc_release(v12);
  objc_release(v13);
  objc_release(v14);
  objc_release(v15);
  objc_release(v17);
  objc_release(v16);
  return objc_autoreleaseReturnValue(v18);
}
