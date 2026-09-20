// -[DLWOpenConnectSocket handleAuthReplyData:] @ 0x100122980
bool __cdecl -[DLWOpenConnectSocket handleAuthReplyData:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v4; // x20
  DLWHTTPMessage *v5; // x19
  unsigned int v6; // w22
  id v7; // x19
  DLWLogger *v8; // x22
  NSString *v9; // x23
  id v10; // x22
  id v11; // x23
  id v12; // x24
  bool v13; // w21
  id v14; // x23
  id v15; // x24
  void *v16; // x23
  NSString *v17; // x24
  id v18; // x23
  void *v19; // x24
  DLWChainSocket *v20; // x20
  DLWNetworkUsage *v21; // x20

  v4 = objc_retain(a3);
  -[DLWOpenConnectSocket appendHTTPResponseData:](self, "appendHTTPResponseData:", v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v6 = -[DLWHTTPMessage isComplete](v5, "isComplete");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket completedAuthResponseDictionary](self, "completedAuthResponseDictionary"));
    if ( v7 )
    {
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("openconnect <%@> auth reply response complete"), v9);
        objc_release(v9);
        objc_release(v8);
      }
      v10 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket configAuthTypeFromDictionary:](self, "configAuthTypeFromDictionary:", v7));
      if ( (unsigned int)objc_msgSend(v10, "isEqualToString:", CFSTR("auth-request")) )
      {
        -[DLWOpenConnectSocket applyAuthInitDictionary:](self, "applyAuthInitDictionary:", v7);
        -[DLWOpenConnectSocket updateAuthPathFromDictionary:](self, "updateAuthPathFromDictionary:", v7);
        -[DLWOpenConnectSocket setHttpResponse:](self, "setHttpResponse:", 0);
        v11 = objc_retainAutoreleasedReturnValue(
                -[DLWOpenConnectSocket requestedAuthFieldsFromDictionary:](
                  self,
                  "requestedAuthFieldsFromDictionary:",
                  v7));
        v12 = objc_retainAutoreleasedReturnValue(
                -[DLWOpenConnectSocket generateReplyXMLForAuthFields:includeGroupSelect:](
                  self,
                  "generateReplyXMLForAuthFields:includeGroupSelect:",
                  v11,
                  -[DLWOpenConnectSocket authRequestIncludesGroupSelectFromDictionary:](
                    self,
                    "authRequestIncludesGroupSelectFromDictionary:",
                    v7)));
        -[DLWOpenConnectSocket sendRequestWithXML:](self, "sendRequestWithXML:", v12);
        objc_release(v12);
        objc_release(v11);
        v13 = 1;
      }
      else
      {
        v14 = objc_retainAutoreleasedReturnValue(
                -[DLWOpenConnectSocket sessionTokenFromAuthReplyDictionary:](
                  self,
                  "sessionTokenFromAuthReplyDictionary:",
                  v7));
        -[DLWOpenConnectSocket setSessionToken:](self, "setSessionToken:", v14);
        objc_release(v14);
        v15 = objc_retainAutoreleasedReturnValue(
                -[DLWOpenConnectSocket cookieHeaderValueIncludingSessionToken:](
                  self,
                  "cookieHeaderValueIncludingSessionToken:",
                  0));
        v16 = objc_msgSend(v15, "length");
        objc_release(v15);
        -[DLWOpenConnectSocket setHttpResponse:](self, "setHttpResponse:", 0);
        v17 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket sessionToken](self, "sessionToken"));
        objc_release(v17);
        if ( v17 || v16 )
        {
          v18 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket generateConnectRequest](self, "generateConnectRequest"));
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "dataUsingEncoding:", 4));
          objc_release(v4);
          v20 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket socket](self, "socket"));
          -[DLWChainSocket writeData:withTimeout:tag:](v20, "writeData:withTimeout:tag:", v19, 0, -1.0);
          objc_release(v20);
          v21 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxyOutBytes:](v21, "proxyOutBytes:", objc_msgSend(v19, "length"));
          objc_release(v21);
          -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 4);
          objc_release(v18);
          v13 = 1;
          v4 = v19;
        }
        else
        {
          -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", CFSTR("failed to parse session token"));
          v13 = 0;
        }
      }
      objc_release(v10);
    }
    else
    {
      v13 = -[DLWOpenConnectSocket sessionState](self, "sessionState") == 3;
    }
    objc_release(v7);
  }
  else
  {
    v13 = 1;
  }
  objc_release(v4);
  return v13;
}
