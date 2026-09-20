// -[DLWServer isInsecure] @ 0x100063fd0
bool __cdecl -[DLWServer isInsecure](DLWServer *self, SEL a2)
{
  _BOOL4 v3; // w0
  NSDictionary *v4; // x19
  id v5; // x20
  unsigned __int8 v6; // w21

  if ( -[DLWServer supportsSelfTLS](self, "supportsSelfTLS")
    || (v3 = -[DLWServer supportsPluginTLS](self, "supportsPluginTLS")) )
  {
    if ( -[DLWServer allowInsecure](self, "allowInsecure") )
    {
      LOBYTE(v3) = 1;
    }
    else
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("allowInsecure")));
      v6 = (unsigned __int8)objc_msgSend(v5, "boolValue");
      objc_release(v5);
      objc_release(v4);
      LOBYTE(v3) = v6;
    }
  }
  return v3;
}
