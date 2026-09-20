// -[DLWProxyStream parseLocalRequestWithData:] @ 0x1001929c8
void __cdecl -[DLWProxyStream parseLocalRequestWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w0

  v4 = objc_retain(a3);
  v5 = -[DLWBaseStream type](self, "type");
  if ( v5 != 3 )
  {
    if ( v5 == 2 )
    {
      -[DLWProxyStream parseDirectRequest:](self, "parseDirectRequest:", v4);
      goto LABEL_9;
    }
    if ( v5 == 1 && (-[DLWProxyStream features](self, "features") & 8) != 0 )
    {
      -[DLWProxyStream readDebugFile](self, "readDebugFile");
      goto LABEL_9;
    }
LABEL_8:
    -[DLWProxyStream rejectNotAllowedPath](self, "rejectNotAllowedPath");
    goto LABEL_9;
  }
  if ( (-[DLWProxyStream features](self, "features") & 0x80) == 0 )
    goto LABEL_8;
  if ( (-[DLWBaseStream flags](self, "flags") & 2) != 0 )
    -[DLWProxyStream parseScriptHttpApi](self, "parseScriptHttpApi");
  else
    -[DLWProxyStream readLocalData](self, "readLocalData");
LABEL_9:
  objc_release(v4);
}
