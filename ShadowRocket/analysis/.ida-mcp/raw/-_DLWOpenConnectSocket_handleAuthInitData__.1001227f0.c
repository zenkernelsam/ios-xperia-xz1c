// -[DLWOpenConnectSocket handleAuthInitData:] @ 0x1001227f0
bool __cdecl -[DLWOpenConnectSocket handleAuthInitData:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  DLWHTTPMessage *v4; // x19
  unsigned int v5; // w21
  id v6; // x19
  DLWLogger *v7; // x21
  NSString *v8; // x22
  id v9; // x21
  id v10; // x22
  bool v11; // w20

  -[DLWOpenConnectSocket appendHTTPResponseData:](self, "appendHTTPResponseData:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v5 = -[DLWHTTPMessage isComplete](v4, "isComplete");
  objc_release(v4);
  if ( !v5 )
    return 1;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket completedAuthResponseDictionary](self, "completedAuthResponseDictionary"));
  if ( v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("openconnect <%@> auth init response complete"), v8);
      objc_release(v8);
      objc_release(v7);
    }
    -[DLWOpenConnectSocket applyAuthInitDictionary:](self, "applyAuthInitDictionary:", v6);
    -[DLWOpenConnectSocket updateAuthPathFromDictionary:](self, "updateAuthPathFromDictionary:", v6);
    -[DLWOpenConnectSocket setHttpResponse:](self, "setHttpResponse:", 0);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket requestedAuthFieldsFromDictionary:](self, "requestedAuthFieldsFromDictionary:", v6));
    v10 = objc_retainAutoreleasedReturnValue(
            -[DLWOpenConnectSocket generateReplyXMLForAuthFields:includeGroupSelect:](
              self,
              "generateReplyXMLForAuthFields:includeGroupSelect:",
              v9,
              -[DLWOpenConnectSocket authRequestIncludesGroupSelectFromDictionary:](
                self,
                "authRequestIncludesGroupSelectFromDictionary:",
                v6)));
    -[DLWOpenConnectSocket sendRequestWithXML:](self, "sendRequestWithXML:", v10);
    -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 3);
    objc_release(v10);
    objc_release(v9);
    v11 = 1;
  }
  else
  {
    v11 = -[DLWOpenConnectSocket sessionState](self, "sessionState") == 2;
  }
  objc_release(v6);
  return v11;
}
