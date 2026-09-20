// -[DLWProxyStream validateHTTPProxyShareAuthentication] @ 0x100193a94
bool __cdecl -[DLWProxyStream validateHTTPProxyShareAuthentication](DLWProxyStream *self, SEL a2)
{
  NSString *v3; // x20
  unsigned __int8 v4; // w21

  if ( !-[DLWProxyStream requiresProxyShareAuthentication](self, "requiresProxyShareAuthentication") )
    return 1;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream proxyAuthorization](self, "proxyAuthorization"));
  v4 = -[DLWProxyStream proxyShareAuthorizationIsValid:](self, "proxyShareAuthorizationIsValid:", v3);
  objc_release(v3);
  if ( (v4 & 1) != 0 )
    return 1;
  -[DLWProxyStream rejectProxyShareAuthentication](self, "rejectProxyShareAuthentication");
  return 0;
}
