// -[DLWOpenConnectSocket generateInitXML] @ 0x1001204c0
id __cdecl -[DLWOpenConnectSocket generateInitXML](DLWOpenConnectSocket *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x22
  id v5; // x19
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v3, "uuid"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v4));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<config-auth client=\"vpn\" type=\"init\" aggregate-auth-version=\"2\">\n    <version who=\"vpn\">Shadowrocket OpenConnect</version>\n    <device-id computer-name=\"iPhone\" device-type=\"iPhone\" platform-version=\"17.0\" unique-id=\"%@\"></device-id>\n</config-auth>"),
           v5));
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
