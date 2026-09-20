// -[DLWScriptHTTPMessage setUrl:] @ 0x1001af45c
void __cdecl -[DLWScriptHTTPMessage setUrl:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  id v5; // x20
  NSString *url; // x0

  v5 = objc_retain(a3);
  if ( v5 )
  {
    url = self->_url;
    if ( !url || !-[NSString isEqualToString:](url, "isEqualToString:", v5) )
      objc_storeStrong((id *)&self->_url, a3);
  }
  objc_release(v5);
}
