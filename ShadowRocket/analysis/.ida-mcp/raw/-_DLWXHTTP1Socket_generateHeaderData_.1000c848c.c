// -[DLWXHTTP1Socket generateHeaderData] @ 0x1000c848c
id __cdecl -[DLWXHTTP1Socket generateHeaderData](DLWXHTTP1Socket *self, SEL a2)
{
  NSString *v3; // x20
  id v4; // x22
  DLWXHTTPConfig *v5; // x20
  NSString *v6; // x23
  id v7; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket uuid](self, "uuid"));
  v4 = objc_retainAutoreleasedReturnValue(
         -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
           self,
           "requestWithMethod:sessionId:sequence:body:grpcHeader:",
           CFSTR("GET"),
           v3,
           0,
           0,
           0));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadAuthority](v5, "downloadAuthority"));
  v7 = objc_retainAutoreleasedReturnValue(
         -[DLWXHTTPSocket http1HeaderDataForRequest:method:authority:contentLength:chunked:connection:](
           self,
           "http1HeaderDataForRequest:method:authority:contentLength:chunked:connection:",
           v4,
           CFSTR("GET"),
           v6,
           0,
           0,
           CFSTR("close")));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
