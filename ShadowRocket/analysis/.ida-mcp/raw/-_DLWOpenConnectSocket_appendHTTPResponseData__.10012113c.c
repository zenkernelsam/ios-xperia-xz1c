// -[DLWOpenConnectSocket appendHTTPResponseData:] @ 0x10012113c
void __cdecl -[DLWOpenConnectSocket appendHTTPResponseData:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPMessage *v5; // x21
  id v6; // x21
  DLWHTTPMessage *v7; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  objc_release(v5);
  if ( !v5 )
  {
    v6 = -[DLWHTTPMessage initEmptyWithIsRequest:](
           objc_alloc(&OBJC_CLASS___DLWHTTPMessage),
           "initEmptyWithIsRequest:",
           0);
    -[DLWOpenConnectSocket setHttpResponse:](self, "setHttpResponse:", v6);
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  -[DLWHTTPMessage appendData:](v7, "appendData:", v4);
  objc_release(v4);
  objc_release(v7);
}
