// -[DLWXHTTP1Socket generateChunkHeaderData] @ 0x1000c8570
id __cdecl -[DLWXHTTP1Socket generateChunkHeaderData](DLWXHTTP1Socket *self, SEL a2)
{
  id v3; // x21
  id v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(
         -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
           self,
           "requestWithMethod:sessionId:sequence:body:grpcHeader:",
           CFSTR("POST"),
           0,
           0,
           0,
           1));
  v4 = objc_retainAutoreleasedReturnValue(
         -[DLWXHTTPSocket http1HeaderDataForRequest:method:contentLength:chunked:connection:](
           self,
           "http1HeaderDataForRequest:method:contentLength:chunked:connection:",
           v3,
           CFSTR("POST"),
           0,
           1,
           CFSTR("close")));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
